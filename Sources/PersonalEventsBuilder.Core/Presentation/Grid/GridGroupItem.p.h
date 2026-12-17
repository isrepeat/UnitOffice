#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridRegion.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    template<typename TData>
    struct GridGroupItem {
        enums::RegionId id;
        GridRegion<TData> region;
    };
}