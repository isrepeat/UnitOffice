#include "UnitOffice/Xml.Core/Deserializer.h"

#include <wrl/client.h>
#include <shlwapi.h>
#include <xmllite.h>

#include <format>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "xmllite.lib")

namespace unitoffice::xml::core::details {
    [[noreturn]] void Node::Fail(std::wstring_view message, std::wstring_view field) const {
        const auto text = std::format(L"XML ({}, {}) {}: {}", this->line, this->column, message, field.empty() ? this->name : field);
        const int size = ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string utf8(size, '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, utf8.data(), size, nullptr, nullptr);
        throw std::invalid_argument(utf8.c_str());
    }

    Node Position(IXmlReader& reader) {
        Node node;
        reader.GetLineNumber(&node.line);
        reader.GetLinePosition(&node.column);
        return node;
    }

    HRESULT Check(HRESULT result, IXmlReader& reader) {
        if (FAILED(result)) {
            Position(reader).Fail(std::format(L"Reader error 0x{:08X}", static_cast<unsigned long>(result)));
        }
        return result;
    }

    Node NamedNode(IXmlReader& reader) {
        auto node = Position(reader);
        const wchar_t* name{};
        Check(reader.GetQualifiedName(&name, nullptr), reader);
        node.name = name;
        return node;
    }

    Node Read(std::string_view xml) {
        // Ограничиваем размер и глубину документа, запрещаем DTD.
        if (xml.empty() || xml.size() > 1024 * 1024) {
            throw std::invalid_argument("Invalid XML configuration size");
        }
        Microsoft::WRL::ComPtr<IStream> stream;
        stream.Attach(::SHCreateMemStream(reinterpret_cast<const BYTE*>(xml.data()), static_cast<UINT>(xml.size())));
        Microsoft::WRL::ComPtr<IXmlReader> reader;
        if (!stream || FAILED(::CreateXmlReader(IID_PPV_ARGS(&reader), nullptr))) {
            throw std::runtime_error("Cannot initialize XML reader");
        }
        auto& input = *reader.Get();
        Check(input.SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit), input);
        Check(input.SetProperty(XmlReaderProperty_MaxElementDepth, 64), input);
        Check(input.SetInput(stream.Get()), input);

        // В стеке остаются только открытые элементы, соседние узлы добавляются после их закрытия.
        Node document;
        std::vector<Node*> parents{ &document };
        XmlNodeType type{};
        while (Check(input.Read(&type), input) == S_OK) {
            if (type == XmlNodeType_Element) {
                auto& node = parents.back()->children.emplace_back(NamedNode(input));
                const bool empty = input.IsEmptyElement();
                while (Check(input.MoveToNextAttribute(), input) == S_OK) {
                    auto& attribute = node.attributes.emplace_back(NamedNode(input));
                    const wchar_t* value{};
                    Check(input.GetValue(&value, nullptr), input);
                    attribute.value = value;
                }
                Check(input.MoveToElement(), input);
                if (!empty) {
                    parents.push_back(&node);
                }
            } else if (type == XmlNodeType_EndElement) {
                parents.pop_back();
            } else if (type == XmlNodeType_Text || type == XmlNodeType_CDATA) {
                Position(input).Fail(L"Unexpected text");
            }
        }
        if (document.children.size() != 1 || parents.size() != 1) {
            throw std::invalid_argument("Expected one XML root");
        }
        return std::move(document.children.front());
    }
}