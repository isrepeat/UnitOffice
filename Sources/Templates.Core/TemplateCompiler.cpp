#include "UnitOffice/Templates.Core/TemplateCompiler.h"

namespace unitoffice::templates::core {
    bool TemplateCompiler::Consume(std::wstring_view token) {
        if (this->index == this->paragraph.size()) {
            return false;
        }
        const auto* placeholder = std::get_if<Placeholder>(&this->paragraph[this->index]);
        if (!placeholder || placeholder->path != token) {
            return false;
        }
        ++this->index;
        return true;
    }

    std::vector<FormatterFn_t> TemplateCompiler::ParseFormatters(std::wstring_view expression, Location location) const {
        std::vector<FormatterFn_t> chain;
        for (auto separator = expression.find(L'|'); separator != expression.npos; separator = expression.find(L'|')) {
            expression.remove_prefix(separator + 1);
            const auto name = expression.substr(0, expression.find(L'|'));
            const auto found = this->formatters.find(name);
            if (found == this->formatters.end()) {
                throw TemplateError(this->source, location, L"Unknown formatter: " + std::wstring{ name });
            }
            chain.push_back(found->second);
        }
        return chain;
    }

    std::wstring TemplateCompiler::st_Describe(const bindings::core::BindingError& bindingError) {
        using Code_t = bindings::core::enums::BindingErrorCode;
        std::wstring message = L"{" + bindingError.path + L"}: ";
        switch (bindingError.bindingErrorCode) {
        case Code_t::InvalidPath:
            message += L"invalid path";
            break;
        case Code_t::UnknownField:
            message += L"unknown field";
            break;
        case Code_t::NotObject:
            message += L"expected object";
            break;
        case Code_t::CollectionScopeRequired:
            message += L"collection requires iteration";
            break;
        case Code_t::OptionalRequired:
            message += L"optional value requires a fallback";
            break;
        default:
            message += L"expected text";
            break;
        }
        message += L" at '" + bindingError.segmentName + L"'";
        if (!bindingError.availableNames.empty()) {
            message += L". Available:";
            for (const auto& name : bindingError.availableNames) {
                message += L" " + name;
            }
        }
        return message;
    }
}