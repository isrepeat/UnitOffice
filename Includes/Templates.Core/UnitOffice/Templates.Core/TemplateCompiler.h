#pragma once
#include <UnitOffice/Bindings.Core/Schema.h>

#include "TemplateError.h"
#include "Template.h"

#include <utility>

namespace unitoffice::templates::core {
    template<class TRoot>
    class CompiledTemplate {
    public:
        using Binding_t = bindings::core::Binding<TRoot, std::wstring_view>;
        using Part_t = std::variant<std::wstring, Binding_t>;

        explicit CompiledTemplate(std::vector<Part_t> parts)
            : parts{ std::move(parts) } {
        }

        std::wstring Render(const TRoot& root) const {
            std::wstring text;
            for (const auto& part : this->parts) {
                if (const auto* literal = std::get_if<std::wstring>(&part)) {
                    text += *literal;
                } else {
                    text += std::get<Binding_t>(part).Read(root);
                }
            }
            return text;
        }

    private:
        std::vector<Part_t> parts;
    };

    struct TemplateCompiler {
        template<class TSchema>
        static CompiledTemplate<typename TSchema::Root_t> st_Compile(const Template& document, const TSchema& schema) {
            using Compiled_t = CompiledTemplate<typename TSchema::Root_t>;
            std::vector<typename Compiled_t::Part_t> parts;
            for (std::size_t index = 0; index < document.paragraphs.size(); ++index) {
                if (index != 0) {
                    parts.emplace_back(L"\n");
                }
                for (const auto& part : document.paragraphs[index]) {
                    if (const auto* literal = std::get_if<std::wstring>(&part)) {
                        parts.emplace_back(*literal);
                        continue;
                    }
                    const auto& placeholder = std::get<Placeholder>(part);
                    auto result = schema.template Resolve<std::wstring_view>(placeholder.path);
                    if (const auto* error = std::get_if<bindings::core::BindingError>(&result)) {
                        throw TemplateError(document.source, placeholder.location, TemplateCompiler::st_Describe(*error));
                    }
                    parts.emplace_back(std::get<typename Compiled_t::Binding_t>(result));
                }
            }
            return Compiled_t{ std::move(parts) };
        }

    private:
        static std::wstring st_Describe(const bindings::core::BindingError& bindingError);
    };
}