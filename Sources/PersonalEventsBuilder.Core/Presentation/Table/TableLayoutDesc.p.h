#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridElement.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridRegion.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableStyle.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableLayoutDesc : framework::grid::GridElement<TableLayoutDesc, framework::grid::GridSizing::Dynamic> {
        enums::RegionId regionId;
        std::span<const framework::grid::GridRegion<const TableColumnLayoutDesc*>> columns;
        TableStyle style;
    };
}