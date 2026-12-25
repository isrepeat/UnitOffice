#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Elements/GridElement.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormButtonLayoutDesc : framework::grid::elements::GridElement<FormButtonLayoutDesc> {
        enums::RegionId regionId;
    };
}