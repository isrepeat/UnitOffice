#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    struct Field {
        int width;
        int height;
        int column;
        enums::RegionId regionId;
        const wchar_t* caption;
    };
}