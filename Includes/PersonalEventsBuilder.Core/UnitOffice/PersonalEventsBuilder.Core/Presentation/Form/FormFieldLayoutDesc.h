#pragma once
#include "../../Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormFieldLayoutDesc {
        enums::RegionId regionId;
        const wchar_t* caption{};
        bool isReadOnly{};
    };
}