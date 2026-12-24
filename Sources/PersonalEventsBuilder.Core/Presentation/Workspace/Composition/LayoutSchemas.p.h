#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/RegionKey.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridRegion.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    template<class TGroups>
    struct FormLayoutSchema {
        grid::GridArea formBounds;
        TGroups composition;
    };

    template<class TGroups>
    FormLayoutSchema(grid::GridArea, TGroups) -> FormLayoutSchema<TGroups>;

    struct TableLayoutSchema {
        RegionKey regionKey;
        std::span<const grid::GridRegion<const table::TableColumnLayoutDesc*>> columns;
    };
}