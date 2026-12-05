#pragma once
#include "GridRegion.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent>
    struct GridLayout {
        int rowCount;
        int columnCount;
        std::vector<GridRegion<TContent>> regions;
    };
}