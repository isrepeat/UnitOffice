#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/RegionKey.h"

#include "../../Enums/CollisionPolicy.p.h"
#include "../../Enums/GridAlignment.p.h"
#include "../../Enums/GridDirection.p.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    struct GridPlacement {
        std::variant<GroupKey, RegionKey> anchor;
        enums::GridDirection direction;
        enums::GridAlignment alignment = enums::GridAlignment::Start;
        int gap = 0;
        enums::CollisionPolicy collisionPolicy = enums::CollisionPolicy::Reject;
    };
}