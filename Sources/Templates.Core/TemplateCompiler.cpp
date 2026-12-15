#include "UnitOffice/Templates.Core/TemplateCompiler.h"

namespace unitoffice::templates::core {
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