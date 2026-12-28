#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::search {
    struct SearchField {
        enums::RegionId regionId;
        excel::core::Column column;
    };
}