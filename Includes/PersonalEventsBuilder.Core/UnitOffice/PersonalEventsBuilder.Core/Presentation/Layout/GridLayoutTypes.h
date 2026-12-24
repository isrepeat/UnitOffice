#pragma once
#include "../Framework/Grid/GridGroupInstance.h"
#include "../Framework/Grid/GridLayoutData.h"
#include "../Content/RegionContent.h"

#include "RegionKey.h"
#include "GroupKey.h"

namespace unitoffice::personaleventsbuilder::core::presentation::layout {
    using GridLayout_t = framework::grid::GridLayoutData<content::RegionContent_t, RegionKey>;
    using GroupInstance_t = framework::grid::GridGroupInstance<GroupKey, GridLayout_t::Entry_t>;
}