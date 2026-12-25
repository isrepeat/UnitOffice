#pragma once
#include "../Enums/CollisionPolicy.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Geometry/GridArea.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Enums/GridAlignment.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Enums/GridDirection.h"

namespace unitoffice::personaleventsbuilder::core::framework::grid::layout {
    struct GridPlacement {
        geometry::GridArea anchor;
        enums::GridDirection direction;
        enums::GridAlignment alignment = enums::GridAlignment::Start;
        int gap = 0;
        enums::CollisionPolicy collisionPolicy = enums::CollisionPolicy::Reject;
    };
}