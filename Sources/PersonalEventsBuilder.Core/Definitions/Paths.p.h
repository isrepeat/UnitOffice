#pragma once
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::definitions {
    inline namespace path {
        struct Row {
            std::size_t index;
            constexpr bool operator==(const Row&) const = default;
        };

        struct Column {
            std::size_t index;
            constexpr bool operator==(const Column&) const = default;
        };

        struct Cell {
            std::size_t row;
            std::size_t column;
            constexpr bool operator==(const Cell&) const = default;
        };
    }
}