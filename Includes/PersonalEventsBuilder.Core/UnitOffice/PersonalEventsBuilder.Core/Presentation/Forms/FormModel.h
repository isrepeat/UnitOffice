#pragma once
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include "FormButtonData.h"
#include "FormFieldDesc.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    using FormRegionData_t = std::variant<FormFieldDesc, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;
}