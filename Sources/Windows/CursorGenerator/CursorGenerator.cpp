#include <winrt/base.h>
#include <shlwapi.h>
#include <windows.h>
#include <xmllite.h>
#include <d2d1_3.h>
#include <d3d11.h>

#include <filesystem>
#include <algorithm>
#include <iostream>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include <array>
#include <cmath>
#include <regex>

#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "xmllite.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d2d1.lib")

namespace fs = std::filesystem;

namespace cursor_generator {
    constexpr std::array<unsigned, 6> sizes{32, 40, 48, 64, 96, 128};

    winrt::com_ptr<IStream> OpenSvg(const fs::path& path) {
        winrt::com_ptr<IStream> stream;
        winrt::check_hresult(::SHCreateStreamOnFileEx(path.c_str(), STGM_READ | STGM_SHARE_DENY_WRITE, 0, FALSE, nullptr, stream.put()));
        return stream;
    }

    double ReadCoordinate(IXmlReader* reader, const wchar_t* name) {
        HRESULT result = reader->MoveToAttributeByName(name, nullptr);
        if (result == S_FALSE) {
            return 0.5;
        }
        winrt::check_hresult(result);
        const wchar_t* value;
        winrt::check_hresult(reader->GetValue(&value, nullptr));
        wchar_t* end;
        double coordinate = std::wcstod(value, &end);
        if (end == value || *end || !(coordinate >= 0 && coordinate <= 1)) {
            throw std::runtime_error("Hotspot coordinates must be numbers in [0, 1].");
        }
        winrt::check_hresult(reader->MoveToElement());
        return coordinate;
    }

    std::array<double, 2> ReadHotspot(const fs::path& path) {
        auto stream = OpenSvg(path);
        winrt::com_ptr<IXmlReader> reader;
        winrt::check_hresult(::CreateXmlReader(__uuidof(IXmlReader), reader.put_void(), nullptr));
        winrt::check_hresult(reader->SetInput(stream.get()));
        XmlNodeType type;
        HRESULT result;
        while ((result = reader->Read(&type)) == S_OK) {
            if (type == XmlNodeType_Element) {
                return {ReadCoordinate(reader.get(), L"data-hotspot-x"), ReadCoordinate(reader.get(), L"data-hotspot-y")};
            }
        }
        winrt::check_hresult(result);
        throw std::runtime_error("Missing SVG document element.");
    }

    template<class T>
    void Append(std::vector<uint8_t>& bytes, T value) {
        const auto* first = reinterpret_cast<const uint8_t*>(&value);
        bytes.insert(bytes.end(), first, first + sizeof(value));
    }

    class SvgRenderer {
        winrt::com_ptr<ID2D1DeviceContext5> context;

    public:
        SvgRenderer() {
            // WARP also works on build agents without a hardware graphics adapter.
            winrt::com_ptr<ID3D11Device> device;
            winrt::check_hresult(::D3D11CreateDevice(
                nullptr,
                D3D_DRIVER_TYPE_WARP,
                nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                nullptr,
                0,
                D3D11_SDK_VERSION,
                device.put(),
                nullptr,
                nullptr
            ));
            winrt::com_ptr<ID2D1Factory1> factory;
            winrt::check_hresult(::D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.put()));
            winrt::com_ptr<ID2D1Device> drawingDevice;
            winrt::check_hresult(factory->CreateDevice(device.as<IDXGIDevice>().get(), drawingDevice.put()));
            winrt::com_ptr<ID2D1DeviceContext> baseContext;
            winrt::check_hresult(drawingDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, baseContext.put()));
            this->context = baseContext.as<ID2D1DeviceContext5>();
        }

        //
        // Api
        //
        std::vector<uint8_t> Render(const fs::path& path, unsigned size) {
            const auto resolution = D2D1::SizeU(size, size);
            const auto viewport = D2D1::SizeF(static_cast<float>(size), static_cast<float>(size));
            const auto format = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
            winrt::com_ptr<ID2D1SvgDocument> svg;
            winrt::check_hresult(this->context->CreateSvgDocument(OpenSvg(path).get(), viewport, svg.put()));
            winrt::com_ptr<ID2D1SvgElement> root;
            svg->GetRoot(root.put());
            if (!root->IsAttributeSpecified(L"viewBox")) {
                D2D1_SVG_LENGTH width{}, height{};
                winrt::check_hresult(root->GetAttributeValue(L"width", &width));
                winrt::check_hresult(root->GetAttributeValue(L"height", &height));
                const D2D1_SVG_VIEWBOX viewBox{
                    0, 0,
                    width.units == D2D1_SVG_LENGTH_UNITS_NUMBER ? width.value : 32.0f,
                    height.units == D2D1_SVG_LENGTH_UNITS_NUMBER ? height.value : 32.0f
                };
                winrt::check_hresult(root->SetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX, &viewBox, sizeof(viewBox)));
            }
            winrt::check_hresult(root->SetAttributeValue(L"width", viewport.width));
            winrt::check_hresult(root->SetAttributeValue(L"height", viewport.height));

            winrt::com_ptr<ID2D1Bitmap1> target;
            winrt::check_hresult(this->context->CreateBitmap(resolution, nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, format), target.put()));
            this->context->SetTarget(target.get());
            this->context->BeginDraw();
            this->context->Clear(D2D1::ColorF(0, 0.0f));
            this->context->DrawSvgDocument(svg.get());
            winrt::check_hresult(this->context->EndDraw());
            this->context->SetTarget(nullptr);

            // Copy the frame to CPU memory and encode the bottom-up DIB and transparency mask.
            auto options = D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
            winrt::com_ptr<ID2D1Bitmap1> bitmap;
            winrt::check_hresult(this->context->CreateBitmap(resolution, nullptr, 0, D2D1::BitmapProperties1(options, format), bitmap.put()));
            winrt::check_hresult(bitmap->CopyFromBitmap(nullptr, target.get(), nullptr));
            BITMAPINFOHEADER header{};
            header.biSize = sizeof(header);
            header.biWidth = size;
            header.biHeight = size * 2;
            header.biPlanes = 1;
            header.biBitCount = 32;
            header.biSizeImage = size * size * 4;
            unsigned maskStride = (size + 31) / 32 * 4;
            std::vector<uint8_t> frame;
            Append(frame, header);
            frame.resize(sizeof(header) + header.biSizeImage + size * maskStride);
            auto* color = frame.data() + sizeof(header);
            auto* mask = color + header.biSizeImage;
            D2D1_MAPPED_RECT mapped{};
            winrt::check_hresult(bitmap->Map(D2D1_MAP_OPTIONS_READ, &mapped));
            for (unsigned y = 0; y < size; ++y) {
                const auto* row = mapped.bits + (size - 1 - y) * mapped.pitch;
                for (unsigned x = 0; x < size; ++x) {
                    unsigned alpha = row[x * 4 + 3];
                    if (!alpha) {
                        mask[y * maskStride + x / 8] |= 128 >> (x % 8);
                    }
                    for (unsigned channel = 0; channel < 3; ++channel) {
                        *color++ = alpha ? static_cast<uint8_t>((row[x * 4 + channel] * 255 + alpha / 2) / alpha) : 0;
                    }
                    *color++ = static_cast<uint8_t>(alpha);
                }
            }
            winrt::check_hresult(bitmap->Unmap());
            return frame;
        }
    };

    void WriteFileAtomically(const fs::path& path, const void* data, size_t length) {
        fs::path temporary = path.wstring() + L"." + std::to_wstring(::GetCurrentProcessId()) + L".tmp";
        try {
            std::ofstream file;
            file.exceptions(std::ios::badbit | std::ios::failbit);
            file.open(temporary, std::ios::binary | std::ios::trunc);
            file.write(static_cast<const char*>(data), length);
            file.close();
            winrt::check_bool(::MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING));
        } catch (...) {
            ::DeleteFileW(temporary.c_str());
            throw;
        }
    }

    void GenerateCursor(SvgRenderer& svgRenderer, const fs::path& path, const fs::path& output) {
        const auto hotspot = ReadHotspot(path);
        std::vector<uint8_t> directory;
        std::vector<uint8_t> pixels;
        Append<uint16_t>(directory, 0);
        Append<uint16_t>(directory, 2);
        Append(directory, static_cast<uint16_t>(sizes.size()));
        for (unsigned size : sizes) {
            auto frame = svgRenderer.Render(path, size);
            Append(directory, static_cast<uint8_t>(size));
            Append(directory, static_cast<uint8_t>(size));
            Append<uint16_t>(directory, 0);
            for (auto coordinate : hotspot) {
                Append<uint16_t>(directory, static_cast<uint16_t>((std::min)(double(size - 1), std::nearbyint(size * coordinate))));
            }
            Append<uint32_t>(directory, static_cast<uint32_t>(frame.size()));
            Append<uint32_t>(directory, static_cast<uint32_t>(6 + 16 * sizes.size() + pixels.size()));
            pixels.insert(pixels.end(), frame.begin(), frame.end());
        }
        directory.insert(directory.end(), pixels.begin(), pixels.end());
        WriteFileAtomically(output, directory.data(), directory.size());
    }
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 3) {
        std::cerr << "Usage: CursorGenerator <svg-directory> <output-directory>\n";
        return 2;
    }
    fs::path current;
    try {
        winrt::init_apartment();
        const fs::path output = argv[2];
        fs::create_directories(output);
        std::vector<fs::path> paths;
        for (const auto& entry : fs::directory_iterator(argv[1])) {
            if (entry.is_regular_file() && ::_wcsicmp(entry.path().extension().c_str(), L".svg") == 0) {
                paths.push_back(entry.path());
            }
        }
        std::sort(paths.begin(), paths.end());
        cursor_generator::SvgRenderer renderer;
        const std::regex identifier("[A-Za-z_][A-Za-z0-9_]*");
        const std::regex reservedWord(
            "abstract|as|base|bool|break|byte|case|catch|char|checked|class|const|continue|decimal|"
            "default|delegate|do|double|else|enum|event|explicit|extern|false|finally|fixed|float|"
            "for|foreach|goto|if|implicit|in|int|interface|internal|is|lock|long|namespace|new|null|"
            "object|operator|out|override|params|private|protected|public|readonly|ref|return|"
            "sbyte|sealed|short|sizeof|stackalloc|static|string|struct|switch|this|throw|true|try|"
            "typeof|uint|ulong|unchecked|unsafe|ushort|using|virtual|void|volatile|while|"
            "__arglist|__makeref|__reftype|__refvalue"
        );
        std::string code = "// Generated by CursorGenerator from the SVG cursor filenames.\nnamespace UDK.WinUI.Layout {\n    public enum CursorName {\n";
        for (const auto& path : paths) {
            current = path;
            auto name = path.stem().string();
            if (!std::regex_match(name, identifier) || name == "CursorName" || name == "value__") {
                throw std::runtime_error("Choose a C# identifier for the cursor filename.");
            }
            cursor_generator::GenerateCursor(renderer, path, output / (name + ".cur"));
            code += "        ";
            if (std::regex_match(name, reservedWord)) {
                code += '@';
            }
            code += name + ",\n";
        }
        code += "    }\n}";
        current = output / "CursorName.g.cs";
        cursor_generator::WriteFileAtomically(current, code.data(), code.size());
        return 0;
    } catch (const winrt::hresult_error& error) {
        std::wcerr << current << L": " << error.message().c_str() << L'\n';
    } catch (const std::exception& error) {
        std::cerr << current << ": " << error.what() << '\n';
    }
    return 1;
}