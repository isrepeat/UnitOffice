#pragma once
#include "../../Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FieldDesc {
        enums::RegionId regionId;
        const wchar_t* caption{};
        bool isReadOnly{};
    };
}