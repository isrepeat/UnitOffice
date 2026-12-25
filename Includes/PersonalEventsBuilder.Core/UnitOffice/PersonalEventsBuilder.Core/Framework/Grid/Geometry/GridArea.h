#pragma once
#include "GridPoint.h"
#include "GridRange.h"
#include "GridSize.h"

namespace unitoffice::personaleventsbuilder::core::framework::grid::geometry {
    struct GridArea {
        int x;
        int y;
        int width;
        int height;

        constexpr GridRange HorizontalRange() const noexcept {
            return { this->x, this->width };
        }

        constexpr GridRange VerticalRange() const noexcept {
            return { this->y, this->height };
        }

        constexpr GridPoint Origin() const noexcept {
            return { this->x, this->y };
        }

        constexpr GridSize Size() const noexcept {
            return { this->width, this->height };
        }

        constexpr bool operator==(const GridArea&) const = default;
    };
}