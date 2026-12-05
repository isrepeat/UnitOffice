#pragma once
#include "GridRegion.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct GridLayout {
        int rowCount;
        int columnCount;
        std::vector<GridRegion> regions;
    };
}