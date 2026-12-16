#pragma once
#include <typeindex>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>

namespace unitoffice::reflaction::core {
    enum class BindingErrorCode {
        InvalidPath,
        UnknownField,
        NotObject,
        TypeMismatch,
        OptionalRequired,
        CollectionScopeRequired,
        NotCollection,
    };

    struct BindingError {
        BindingErrorCode code;
        std::wstring path;
        std::size_t segment;
        std::type_index expectedType;
        std::optional<std::type_index> actualType;
        std::vector<std::wstring> availableNames;
    };
}