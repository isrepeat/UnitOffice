#pragma once
#include "GridLayoutEntry.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::framework::grid::layout {
    template<typename TData, typename TKey>
    struct GridLayoutData {
        geometry::GridArea gridBounds{};
        geometry::GridArea contentBounds{};
        using Region_t = elements::GridRegion<TData>;
        using Entry_t = GridLayoutEntry<TData, TKey>;
        std::vector<Entry_t> entries;

        const Region_t* Find(const TKey& key) const & {
            for (const auto& entry : this->entries) {
                if (entry.key == key) {
                    return &entry.region;
                }
            }
            return nullptr;
        }

        const Region_t* Find(const TKey& key) const && = delete;
    };
}