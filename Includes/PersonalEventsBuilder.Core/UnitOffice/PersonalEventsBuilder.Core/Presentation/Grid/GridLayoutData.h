#pragma once
#include "GridLayoutEntry.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TData, typename TKey>
    struct GridLayoutData {
        GridArea gridBounds{};
        GridArea contentBounds{};
        using Region_t = GridRegion<TData>;
        using Entry = GridLayoutEntry<TData, TKey>;
        std::vector<Entry> entries;

        const Region_t* Find(const TKey& key) const & {
            for (const auto& entry : this->entries) {
                if (entry.key == key) {
                    return &entry.region;
                }
            }
            return nullptr;
        }

        const Region_t* Find(const TKey& key) const && = delete;

        const Region_t* FindRegion(const TKey& key) const & {
            return this->Find(key);
        }

        const Region_t* FindRegion(const TKey& key) const && = delete;
    };
}