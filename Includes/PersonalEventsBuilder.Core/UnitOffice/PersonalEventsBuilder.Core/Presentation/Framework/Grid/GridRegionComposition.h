#pragma once
#include "GridRegion.h"

#include <stdexcept>
#include <cstddef>
#include <memory>
#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<typename TElement, std::size_t TSize>
    struct GridRegionComposition {
        std::array<GridRegion<const TElement*>, TSize> regions{};

        constexpr GridArea operator[](const TElement& element) const {
            for (const auto& region : this->regions) {
                if (region.content == std::addressof(element)) {
                    return region.bounds;
                }
            }
            throw std::invalid_argument("Element is absent from grid composition");
        }
    };
}