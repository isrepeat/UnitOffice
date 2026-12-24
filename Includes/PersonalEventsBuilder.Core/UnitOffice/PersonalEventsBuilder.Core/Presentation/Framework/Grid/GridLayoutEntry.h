#pragma once
#include "GridRegion.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<typename TData, typename TKey>
    struct GridLayoutEntry {
        GridRegion<TData> region;
        std::optional<TKey> key;
    };
}