#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridElement.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridArea.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GridDirection.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormButtonLayoutDesc : grid::GridElement<FormButtonLayoutDesc> {
        enums::GroupId groupId;
        enums::RegionId regionId;
        grid::GridArea anchor;
        enums::GridDirection direction;
    };
}