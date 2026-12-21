#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Grid/GridArea.h"

#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    struct TableGeometry {
        std::vector<int> columnWidths;
        std::vector<int> rowHeights;
        int headerHeight{};
    };

    struct TableContent {
        std::shared_ptr<const excel::core::Table<std::wstring>> data;
        TableGeometry geometry;

        grid::GridArea Bounds() const;
    };
}