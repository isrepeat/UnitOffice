#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../../Framework/Grid/Elements/GridElement.h"
#include "../../Enums/RegionId.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc : framework::grid::elements::GridElement<TableColumnLayoutDesc> {
        excel::core::Column source;
        const wchar_t* caption{};
        std::optional<enums::RegionId> searchField;
        const wchar_t* resultName{};
    };
}