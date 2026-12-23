#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/TableGeometry.h"

#include "../TableStyles.p.h"

#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    TableGeometry TableGeometry::st_Create(const excel::core::Table<std::wstring>& table) {
        TableGeometry geometry;
        geometry.headerHeight = style::StyleResolver::st_Resolve(TableHeader{}).height.value();

        // Имена колонок доступны после выполнения запроса.
        geometry.columnWidths.reserve(table.ColumnCount());
        for (std::size_t index = 0; index < table.ColumnCount(); ++index) {
            const excel::core::Column column{ .name = table.ColumnAt(index).Metadata() };
            geometry.columnWidths.push_back(style::StyleResolver::st_Resolve(column).width.value());
        }

        // Номер строки данных не учитывает заголовок.
        geometry.rowHeights.reserve(table.RowCount());
        for (std::size_t index = 0; index < table.RowCount(); ++index) {
            const auto row = excel::core::Rows::At(index);
            geometry.rowHeights.push_back(style::StyleResolver::st_Resolve(row).height.value());
        }
        return geometry;
    }
}