#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "TablePresentation.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    struct PresentedTable {
        PresentedTable(unitoffice::excel::core::Table<std::wstring> table, const TablePresentation& tablePresentation);

        unitoffice::excel::core::Table<std::wstring> table;
        std::vector<int> columnWidths;
        std::vector<int> rowHeights;
        int width = 0;
        int height = 0;
    };
}