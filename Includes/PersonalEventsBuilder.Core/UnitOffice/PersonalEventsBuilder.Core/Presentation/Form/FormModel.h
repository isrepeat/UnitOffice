#pragma once
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include "FormButtonData.h"
#include "Field.h"

#include <variant>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    using FormRegionData_t = std::variant<std::shared_ptr<Field>, FormButtonData>;
    using FormLayout_t = grid::GridLayoutData<FormRegionData_t, grid::RegionKey>;
}