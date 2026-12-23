#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct TableGeometry {
        std::vector<int> columnWidths;
        std::vector<int> rowHeights;
        int headerHeight{};

        static TableGeometry st_Create(const excel::core::Table<std::wstring>& table);
    };
}