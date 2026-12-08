#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::forms {
    using FormLayout_t = grid::GridLayoutData<enums::RegionId, grid::RegionKey>;
}