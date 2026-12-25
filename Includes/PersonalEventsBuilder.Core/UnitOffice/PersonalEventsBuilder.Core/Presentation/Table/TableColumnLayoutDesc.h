#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../../Framework/Grid/Elements/GridElement.h"

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc : framework::grid::elements::GridElement<TableColumnLayoutDesc> {
        excel::core::Column source;
        const wchar_t* caption{};
    };
}