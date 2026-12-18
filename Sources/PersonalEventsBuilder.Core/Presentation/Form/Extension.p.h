#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridRegion.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/RegionKey.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include <optional>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct Extension {
        enums::Placement placement;
        enums::GroupId groupId;
        std::span<const grid::GridRegion<const FormFieldLayoutDesc*>> fields;
        std::optional<grid::RegionKey> anchor;
    };
}