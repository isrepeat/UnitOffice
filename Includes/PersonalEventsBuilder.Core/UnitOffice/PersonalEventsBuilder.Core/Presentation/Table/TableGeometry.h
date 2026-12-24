#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Grid/GridRegion.h"
#include "../Grid/GridArea.h"

#include "TableColumnLayoutDesc.h"

#include <string>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableGeometry {
        // Колонки заданы в координатах сетки, строки отсчитываются от начала таблицы.
        std::vector<grid::GridRange> columns;
        std::vector<grid::GridRange> rows;
        int headerHeight{};

        static TableGeometry st_Create(
            const excel::core::Table<std::wstring>& data,
            std::span<const grid::GridRegion<const table::TableColumnLayoutDesc*>> columns = {}
        );

        void RecalculateRows(std::size_t count);
        grid::GridArea Bounds() const;

    private:
        static int st_Extent(std::span<const grid::GridRange> ranges, int origin);
    };
}