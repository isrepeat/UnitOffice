#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct FieldSpec {
        enums::RegionId regionId;
        const wchar_t* caption;
        std::optional<int> column{};
    };
}