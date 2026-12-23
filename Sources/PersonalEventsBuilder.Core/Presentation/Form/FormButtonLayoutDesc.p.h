#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridElement.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormButtonLayoutDesc : grid::GridElement<FormButtonLayoutDesc> {
        enums::RegionId regionId;
    };
}