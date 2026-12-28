#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Enums/RegionId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc : framework::grid::elements::GridElement<TableColumnLayoutDesc> {
        excel::core::Column source;
        const wchar_t* caption{};
        std::span<const enums::RegionId> searchFields{};
        const wchar_t* resultName{};
    };
}