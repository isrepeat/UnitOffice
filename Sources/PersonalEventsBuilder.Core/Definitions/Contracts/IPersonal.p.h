#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

namespace unitoffice::personaleventsbuilder::core::definitions::contracts {
    struct IPersonal {
        using Value_t = data::Personal;
    };

    struct IReport {
        using Value_t = data::Report;
    };
}