#pragma once
#include <cstddef>

namespace unitoffice::excel::core {
    struct Row {
        std::size_t index;

        constexpr bool operator==(const Row&) const = default;
    };

    struct Rows {
        static constexpr Row At(std::size_t index) {
            return Row{ index };
        }
    };
}