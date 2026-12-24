#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Enums/GridAlignment.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Enums/GridDirection.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridArea.h"

#include "../Enums/CollisionPolicy.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    struct GridPlacement {
        GridArea anchor;
        enums::GridDirection direction;
        enums::GridAlignment alignment = enums::GridAlignment::Start;
        int gap = 0;
        enums::CollisionPolicy collisionPolicy = enums::CollisionPolicy::Reject;
    };
}