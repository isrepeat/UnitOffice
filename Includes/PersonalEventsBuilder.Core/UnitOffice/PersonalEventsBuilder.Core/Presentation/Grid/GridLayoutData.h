#pragma once
#include "GridRegion.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent>
    struct GridLayoutData {
        GridArea bounds{};
        std::vector<GridRegion<TContent>> regions;
    };
}