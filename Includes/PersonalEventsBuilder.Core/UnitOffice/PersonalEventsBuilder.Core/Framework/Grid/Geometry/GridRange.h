#pragma once
#include <stdexcept>
#include <cstdint>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::framework::grid::geometry {
    struct GridRange {
        int offset;
        int size;

        // Правая граница не входит в диапазон.
        constexpr std::int64_t End() const noexcept {
            return std::int64_t{ this->offset } + this->size;
        }

        constexpr void Validate() const {
            if (this->size <= 0) {
                throw std::invalid_argument("Invalid grid extent");
            }
            if (!std::in_range<int>(this->End())) {
                throw std::overflow_error("Grid coordinate overflow");
            }
        }

        constexpr GridRange SpanTo(GridRange last) const {
            this->Validate();
            last.Validate();
            if (last.offset < this->offset || last.End() < this->End()) {
                throw std::invalid_argument("Reversed grid span");
            }
            const auto length = last.End() - this->offset;
            if (!std::in_range<int>(length)) {
                throw std::overflow_error("Grid extent overflow");
            }
            return { this->offset, static_cast<int>(length) };
        }

        constexpr bool operator==(const GridRange&) const = default;
    };
}