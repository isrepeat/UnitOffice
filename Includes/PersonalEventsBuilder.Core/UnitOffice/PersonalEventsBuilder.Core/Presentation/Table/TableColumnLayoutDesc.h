#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../Grid/GridElement.h"

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableColumnLayoutDesc : grid::GridElement<TableColumnLayoutDesc> {
        excel::core::Column source;
        const wchar_t* caption{};
    };
}