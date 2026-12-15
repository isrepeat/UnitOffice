#pragma once

namespace unitoffice::bindings::core::enums {
    enum class BindingErrorCode {
        InvalidPath,
        UnknownField,
        NotObject,
        TypeMismatch,
        CollectionScopeRequired,
        NotCollection,
        OptionalRequired,
    };
}