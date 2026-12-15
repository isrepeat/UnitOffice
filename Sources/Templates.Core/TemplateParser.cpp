#include "UnitOffice/Templates.Core/TemplateParser.h"

#include <wrl/client.h>
#include <shlwapi.h>
#include <xmllite.h>

#include "UnitOffice/Templates.Core/TemplateError.h"

#include <fstream>
#include <utility>
#include <format>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "xmllite.lib")

namespace unitoffice::templates::core {
    namespace details {
        constexpr std::size_t maxBytes = 1024 * 1024;

        Location Position(IXmlReader& reader) {
            UINT line = 1;
            UINT column = 1;
            reader.GetLineNumber(&line);
            reader.GetLinePosition(&column);
            return { static_cast<int>(line), static_cast<int>(column) };
        }

        void Check(HRESULT result, IXmlReader& reader, std::wstring_view source) {
            if (FAILED(result)) {
                throw TemplateError(source, details::Position(reader), std::format(L"XML error 0x{:08X}", static_cast<DWORD>(result)));
            }
        }

        std::wstring_view Name(IXmlReader& reader, std::wstring_view source) {
            const wchar_t* name{};
            details::Check(reader.GetQualifiedName(&name, nullptr), reader, source);
            return name;
        }

        std::wstring_view Value(IXmlReader& reader, std::wstring_view source) {
            const wchar_t* value{};
            details::Check(reader.GetValue(&value, nullptr), reader, source);
            return value;
        }

        void ParseText(Paragraph_t& paragraph, std::wstring_view text, Location location, std::wstring_view source) {
            // Отступы многострочного XML не входят в текст абзаца.
            std::wstring literal;
            for (std::size_t index = 0; index < text.size();) {
                const auto ch = text[index];
                if (ch == L'\n' || ch == L'\r') {
                    ++location.line;
                    location.column = 1;
                    ++index;
                    while (index < text.size() && (text[index] == L' ' || text[index] == L'\t')) {
                        ++index;
                        ++location.column;
                    }
                    while (!literal.empty() && (literal.back() == L' ' || literal.back() == L'\t')) {
                        literal.pop_back();
                    }
                    continue;
                }
                if (ch != L'{' && ch != L'}') {
                    literal += ch;
                    ++location.column;
                    ++index;
                    continue;
                }

                // Парные скобки задают литерал, одиночные ограничивают путь.
                if (index + 1 < text.size() && text[index + 1] == ch) {
                    literal += ch;
                    location.column += 2;
                    index += 2;
                    continue;
                }
                if (ch == L'}') {
                    throw TemplateError(source, location, L"Unexpected '}'");
                }
                const auto end = text.find_first_of(L"{}\r\n", index + 1);
                if (end == text.npos || text[end] != L'}' || end == index + 1) {
                    throw TemplateError(source, location, L"Expected {field.path}");
                }
                if (!literal.empty()) {
                    paragraph.emplace_back(std::move(literal));
                    literal.clear();
                }
                const auto token = text.substr(index + 1, end - index - 1);
                if (token == L"#space" || token == L"#newline") {
                    paragraph.emplace_back(token == L"#space" ? L" " : L"\n");
                } else {
                    paragraph.emplace_back(Placeholder{ std::wstring{ token }, location });
                }
                location.column += static_cast<int>(end - index + 1);
                index = end + 1;
            }
            if (!literal.empty()) {
                paragraph.emplace_back(std::move(literal));
            }
        }

        void StartElement(IXmlReader& reader, Template& document, UINT depth) {
            const auto& source = document.source;
            const auto location = details::Position(reader);
            UINT count{};
            details::Check(reader.GetAttributeCount(&count), reader, source);
            const auto name = details::Name(reader, source);
            if (depth == 0 && name == L"template" && document.id.empty()) {
                if (!count || count > 2 || reader.MoveToFirstAttribute() != S_OK) {
                    throw TemplateError(source, location, L"Expected template id and optional culture");
                }
                do {
                    const auto attribute = details::Name(reader, source);
                    if (attribute == L"id") {
                        document.id = details::Value(reader, source);
                    } else if (attribute == L"culture" && !details::Value(reader, source).empty()) {
                        document.culture = details::Value(reader, source);
                    } else {
                        throw TemplateError(source, location, L"Expected template id and optional culture");
                    }
                } while (reader.MoveToNextAttribute() == S_OK);
                details::Check(reader.MoveToElement(), reader, source);
                if (document.id.find_first_not_of(L" \t\r\n") == document.id.npos) {
                    throw TemplateError(source, location, L"Empty template id");
                }
            } else if (depth == 1 && name == L"paragraph" && count == 0) {
                document.paragraphs.emplace_back();
            } else {
                throw TemplateError(source, location, L"Expected <template id=\"...\"> with <paragraph> elements");
            }
        }

        Template Parse(IXmlReader& reader, std::wstring_view source) {
            Template document{ std::wstring{ source } };
            XmlNodeType node{};
            HRESULT result{};
            while ((result = reader.Read(&node)) == S_OK) {
                UINT depth{};
                details::Check(reader.GetDepth(&depth), reader, source);
                switch (node) {
                case XmlNodeType_Element:
                    details::StartElement(reader, document, depth);
                    break;
                case XmlNodeType_Text:
                case XmlNodeType_CDATA:
                    if (depth != 2 || document.paragraphs.empty()) {
                        throw TemplateError(source, details::Position(reader), L"Text outside paragraph");
                    }
                    details::ParseText(document.paragraphs.back(), details::Value(reader, source), details::Position(reader), source);
                    break;
                case XmlNodeType_Whitespace:
                case XmlNodeType_XmlDeclaration:
                case XmlNodeType_Comment:
                case XmlNodeType_EndElement:
                    break;
                default:
                    throw TemplateError(source, details::Position(reader), L"Unsupported XML node");
                }
            }
            details::Check(result, reader, source);
            if (document.paragraphs.empty()) {
                throw TemplateError(source, details::Position(reader), L"Missing paragraph");
            }
            return document;
        }
    } // namespace details

    Template TemplateParser::st_Parse(std::string_view xml, std::wstring_view source) {
        // Ограничиваем размер до передачи буфера в WinAPI.
        if (xml.empty() || xml.size() > details::maxBytes) {
            throw TemplateError(source, {}, L"Expected 1 byte to 1 MiB of XML");
        }
        Microsoft::WRL::ComPtr<IStream> stream;
        stream.Attach(::SHCreateMemStream(reinterpret_cast<const BYTE*>(xml.data()), static_cast<UINT>(xml.size())));
        Microsoft::WRL::ComPtr<IXmlReader> reader;
        if (!stream || FAILED(::CreateXmlReader(IID_PPV_ARGS(&reader), nullptr))) {
            throw TemplateError(source, {}, L"Cannot initialize XmlLite");
        }

        // Шаблон самодостаточен. DTD и внешние сущности запрещены.
        details::Check(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit), *reader.Get(), source);
        details::Check(reader->SetInput(stream.Get()), *reader.Get(), source);
        return details::Parse(*reader.Get(), source);
    }

    Template TemplateParser::st_Load(const std::filesystem::path& path) {
        std::ifstream file{ path, std::ios::binary | std::ios::ate };
        if (!file) {
            throw TemplateError(path.wstring(), {}, L"Cannot open template");
        }
        const auto size = file.tellg();
        if (size <= 0 || size > static_cast<std::streamoff>(details::maxBytes)) {
            throw TemplateError(path.wstring(), {}, L"Expected 1 byte to 1 MiB of XML");
        }
        std::string xml(static_cast<std::size_t>(size), '\0');
        file.seekg(0);
        if (!file.read(xml.data(), static_cast<std::streamsize>(xml.size()))) {
            throw TemplateError(path.wstring(), {}, L"Cannot read template");
        }
        return TemplateParser::st_Parse(xml, path.wstring());
    }
}