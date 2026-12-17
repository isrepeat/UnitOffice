#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/RegionKey.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include "Field.p.h"

#include <optional>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct Extension {
        enums::Placement placement;
        enums::GroupId groupId;
        std::span<const Field> fields;
        std::optional<grid::RegionKey> anchor;
    };
}