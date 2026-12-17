#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include "../../../Enums/Element.p.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::geometry {
    struct Context {
        enums::Element element;
        std::optional<enums::GroupId> groupId;
        std::optional<enums::RegionId> regionId;
    };
}