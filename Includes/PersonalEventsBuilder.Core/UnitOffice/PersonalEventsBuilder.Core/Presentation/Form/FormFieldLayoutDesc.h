#pragma once
#include "../Framework/Grid/GridElement.h"
#include "../../Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormFieldLayoutDesc : framework::grid::GridElement<FormFieldLayoutDesc> {
        enums::RegionId regionId;
        const wchar_t* caption{};
        bool isReadOnly{};
    };
}