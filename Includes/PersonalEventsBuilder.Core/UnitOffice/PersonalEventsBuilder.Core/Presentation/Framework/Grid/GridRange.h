#pragma once
#include <cstdint>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    struct GridRange {
        int offset;
        int size;

        // Правая граница не входит в диапазон.
        constexpr std::int64_t End() const noexcept {
            return std::int64_t{ this->offset } + this->size;
        }

        constexpr bool operator==(const GridRange&) const = default;
    };
}