#pragma once
#include "GridPoint.h"
#include "GridRange.h"
#include "GridSize.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    struct GridArea {
        int x;
        int y;
        int width;
        int height;

        constexpr GridRange Horizontal() const noexcept {
            return { this->x, this->width };
        }

        constexpr GridRange Vertical() const noexcept {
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