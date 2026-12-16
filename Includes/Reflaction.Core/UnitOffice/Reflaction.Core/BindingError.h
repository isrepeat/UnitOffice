#pragma once
#include <string_view>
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

        std::wstring_view SegmentName() const noexcept {
            std::wstring_view remaining{ this->path };
            for (std::size_t index = 0; index < this->segment; ++index) {
                const auto dot = remaining.find(L'.');
                if (dot == remaining.npos) {
                    return {};
                }
                remaining.remove_prefix(dot + 1);
            }
            return remaining.substr(0, remaining.find(L'.'));
        }
    };
}