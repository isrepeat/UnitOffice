#pragma once
#include "GridPresentationParams.h"
#include "GridArea.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TData>
    struct GridRegion {
        using GridRegionData_t = TData;

        GridArea bounds{};
        TData content{};
        GridPresentationParams presentation{};
    };
}