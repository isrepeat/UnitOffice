#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../../Enums/RegionId.h"

#include "TablePresentation.h"

#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    struct PresentedColumn {
        int index;
        int start;
        int width;
    };

    struct PresentedColumns {
        std::map<enums::RegionId, PresentedColumn> columns;

        const PresentedColumn* Find(enums::RegionId regionId) const {
            const auto found = this->columns.find(regionId);
            return found == this->columns.end() ? nullptr : &found->second;
        }
    };

    struct PresentedTable : PresentedColumns {
        PresentedTable(
            unitoffice::excel::core::Table<std::wstring> table,
            const TablePresentation& tablePresentation,
            const std::map<enums::RegionId, int>& columnIndices = {}
        );

        unitoffice::excel::core::Table<std::wstring> table;
        std::vector<int> columnWidths;
        std::vector<int> rowHeights;
        int width = 0;
        int height = 0;
    };
}