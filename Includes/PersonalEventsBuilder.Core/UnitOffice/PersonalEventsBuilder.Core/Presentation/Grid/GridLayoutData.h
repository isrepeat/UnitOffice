#pragma once
#include "GridRegion.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent, typename TKey>
    struct GridLayoutData {
        GridArea gridBounds{};
        GridArea contentBounds{};
        using Region_t = GridRegion<TContent, TKey>;
        std::vector<Region_t> regions;

        const Region_t* FindRegion(const TKey& key) const & {
            for (const auto& region : this->regions) {
                if (region.key == key) {
                    return &region;
                }
            }
            return nullptr;
        }

        const Region_t* FindRegion(const TKey& key) const && = delete;
    };
}