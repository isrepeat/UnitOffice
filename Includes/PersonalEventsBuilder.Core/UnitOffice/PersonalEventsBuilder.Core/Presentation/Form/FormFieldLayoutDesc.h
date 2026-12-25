#pragma once
#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Enums/RegionId.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct FormFieldLayoutDesc : framework::grid::elements::GridElement<FormFieldLayoutDesc> {
        enums::RegionId regionId;
        const wchar_t* caption{};
        bool isReadOnly{};
    };
}