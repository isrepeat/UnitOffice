#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridElement.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridRegion.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableLayoutDesc : grid::GridElement<TableLayoutDesc, grid::GridSizing::Dynamic> {
        enums::RegionId regionId;
        std::span<const grid::GridRegion<const TableColumnLayoutDesc*>> columns;
    };
}