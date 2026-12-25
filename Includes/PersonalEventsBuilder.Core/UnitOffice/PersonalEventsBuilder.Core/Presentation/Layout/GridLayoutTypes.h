#pragma once
#include "../Content/RegionContent.h"
#include "../../Framework/Grid/Groups/GridGroupInstance.h"
#include "../../Framework/Grid/Layout/GridLayoutData.h"

#include "RegionKey.h"
#include "GroupKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    using GridLayout_t = framework::grid::layout::GridLayoutData<content::RegionContent_t, RegionKey>;
    using GroupInstance_t = framework::grid::groups::GridGroupInstance<GroupKey, GridLayout_t::Entry_t>;
}