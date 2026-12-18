#pragma once
#include "../../Enums/RegionId.h"
#include "../../Data/FieldDesc.h"

#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormFieldLayoutDesc {
        const data::FieldDesc<std::wstring>& fieldDesc;
        enums::RegionId regionId;
        const wchar_t* caption{};
        bool isReadOnly{};
    };
}