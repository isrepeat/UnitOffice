#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridArea.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GridAlignment.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GridDirection.h"

#include "../../Enums/CollisionPolicy.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    struct GridPlacement {
        GridArea anchor;
        enums::GridDirection direction;
        enums::GridAlignment alignment = enums::GridAlignment::Start;
        int gap = 0;
        enums::CollisionPolicy collisionPolicy = enums::CollisionPolicy::Reject;
    };
}