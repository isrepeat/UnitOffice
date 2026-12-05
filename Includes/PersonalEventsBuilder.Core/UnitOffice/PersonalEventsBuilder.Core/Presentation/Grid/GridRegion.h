#pragma once
#include "GridPresentationParams.h"
#include "GridArea.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TContent>
    struct GridRegion {
        GridArea bounds{};
        TContent content{};
        GridPresentationParams presentation{};
    };
}