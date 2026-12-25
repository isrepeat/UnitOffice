#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Framework/Grid/GridRegion.h"
#include "../Framework/Grid/GridArea.h"

#include "TableColumnLayoutDesc.h"
#include "TableStyle.h"

#include <string>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableGeometry {
        // Колонки заданы в координатах сетки, строки отсчитываются от начала таблицы.
        std::vector<framework::grid::GridRange> columns;
        std::vector<framework::grid::GridRange> rows;
        int headerHeight{};

        static TableGeometry st_Create(
            const excel::core::Table<std::wstring>& data,
            const TableStyle& tableStyle,
            std::span<const framework::grid::GridRegion<const table::TableColumnLayoutDesc*>> columns = {}
        );

        void RecalculateRows(std::size_t count);
        framework::grid::GridArea Bounds() const;

    private:
        decltype(TableStyle::row) resolveRowStyle{};

        static int st_Extent(std::span<const framework::grid::GridRange> ranges, int origin);
    };
}