#pragma once
#include "../Elements/GridRegion.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::framework::grid::layout {
    template<typename TData, typename TKey>
    struct GridLayoutEntry {
        elements::GridRegion<TData> region;
        std::optional<TKey> key;
    };
}