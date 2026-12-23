#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/TableGeometry.h"

#include "../../Definitions/StyleTraitsSpecializations.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridCompositor.h"

#include <stdexcept>
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    TableGeometry TableGeometry::st_Create(
        const excel::core::Table<std::wstring>& data,
        std::span<const grid::GridRegion<const table::TableColumnLayoutDesc*>> columns
    ) {
        if (!columns.empty() && columns.size() != data.ColumnCount()) {
            throw std::invalid_argument("Column count does not match composition");
        }
        TableGeometry geometry;
        geometry.headerHeight = style::StyleResolver::st_Resolve(table::TableHeader{}).height.value();

        // Для таблицы без декларации размещаем колонки последовательно по именам результата.
        geometry.columns.reserve(data.ColumnCount());
        for (std::size_t index = 0; index < data.ColumnCount(); ++index) {
            if (!columns.empty()) {
                geometry.columns.push_back(columns[index].bounds.Horizontal());
                continue;
            }
            const table::TableColumnLayoutDesc column{ .source = { .name = data.ColumnAt(index).Metadata() } };
            const int x = index ? static_cast<int>(geometry.columns.back().End()) : 0;
            geometry.columns.push_back(grid::GridCompositor::st_At({ x, 0 }, { column.GetStyle().width.value(), 1 }).Horizontal());
        }

        // Номер строки данных не учитывает заголовок, её смещение учитывает.
        geometry.rows.reserve(data.RowCount());
        int y = geometry.headerHeight;
        for (std::size_t index = 0; index < data.RowCount(); ++index) {
            const auto row = excel::core::Rows::At(index);
            const int height = style::StyleResolver::st_Resolve(row).height.value();
            const auto range = grid::GridCompositor::st_At({ 0, y }, { 1, height }).Vertical();
            geometry.rows.push_back(range);
            y = static_cast<int>(range.End());
        }
        return geometry;
    }
}