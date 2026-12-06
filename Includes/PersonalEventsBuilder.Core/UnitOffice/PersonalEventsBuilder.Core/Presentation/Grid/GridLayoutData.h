#pragma once
#include "GridRegion.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent>
    struct GridLayoutData {
        GridArea bounds{};
        int centerColumn = 0;
        int centerWidth = 0;
        std::vector<GridRegion<TContent>> regions;
    };
}