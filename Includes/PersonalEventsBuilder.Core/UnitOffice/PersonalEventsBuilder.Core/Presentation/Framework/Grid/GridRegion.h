#pragma once
#include "GridPresentationParams.h"
#include "GridArea.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<typename TData>
    struct GridRegion {
        GridArea bounds{};
        TData content{};
        GridPresentationParams presentation{};
    };
}