#pragma once
#include "../Geometry/GridArea.h"

#include "GridPresentationParams.h"

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    template<typename TData>
    struct GridRegion {
        geometry::GridArea bounds{};
        TData content{};
        GridPresentationParams presentation{};
    };
}