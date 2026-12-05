#pragma once
#include "GridPresentationParams.h"
#include "GridContent.h"
#include "GridArea.h"

namespace unitoffice::personaleventsbuilder::core {
    struct GridRegion {
        GridArea bounds{};
        GridContent content{};
        GridPresentationParams presentation{};
    };
}