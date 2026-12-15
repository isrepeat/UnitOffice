#pragma once
#include "Enums/BindingErrorCode.h"
#include "Enums/FieldKind.h"

#include <type_traits>
#include <typeindex>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>

namespace unitoffice::bindings::core {
    struct FieldInfo {
        std::wstring name;
        enums::FieldKind fieldKind;
        std::type_index typeIndex;
        bool isOptional;
        std::vector<FieldInfo> children;
    };

    struct BindingError {
        enums::BindingErrorCode bindingErrorCode;
        std::wstring path;
        std::size_t segment;
        std::wstring segmentName;
        std::type_index expectedType{ typeid(void) };
        std::optional<FieldInfo> actualField;
        std::vector<std::wstring> availableNames;
    };

    namespace details {
        template<class T>
        struct Value {
            using Type_t = T;
            static constexpr bool isOptional = false;
        };

        template<class T>
        struct Value<std::optional<T>> {
            using Type_t = T;
            static constexpr bool isOptional = true;
        };

        template<class T>
        using Value_t = Value<std::remove_cv_t<T>>;
    }
}