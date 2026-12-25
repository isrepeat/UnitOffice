#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableGeometry.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridCompositor.h"

#include <stdexcept>
#include <utility>
#include <cstdint>
#include <cstddef>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    TableGeometry TableGeometry::st_Create(
        const excel::core::Table<std::wstring>& data,
        const TableStyle& tableStyle,
        std::span<const framework::grid::GridRegion<const table::TableColumnLayoutDesc*>> columns
    ) {
        if (!columns.empty() && columns.size() != data.ColumnCount()) {
            throw std::invalid_argument("Column count does not match composition");
        }
        if (!tableStyle.row || (columns.empty() && !tableStyle.column) || tableStyle.header.height.value_or(0) <= 0) {
            throw std::invalid_argument("Invalid table style");
        }
        TableGeometry geometry;
        geometry.headerHeight = *tableStyle.header.height;
        geometry.resolveRowStyle = tableStyle.row;

        // Для таблицы без декларации размещаем колонки последовательно по именам результата.
        geometry.columns.reserve(data.ColumnCount());
        for (std::size_t index = 0; index < data.ColumnCount(); ++index) {
            if (!columns.empty()) {
                geometry.columns.push_back(columns[index].bounds.Horizontal());
                continue;
            }
            const table::TableColumnLayoutDesc column{ .source = { .name = data.ColumnAt(index).Metadata() } };
            const int x = index ? static_cast<int>(geometry.columns.back().End()) : 0;
            const int width = tableStyle.column(column).width.value();
            geometry.columns.push_back(framework::grid::GridCompositor::st_At({ x, 0 }, { width, 1 }).Horizontal());
        }

        geometry.RecalculateRows(data.RowCount());
        return geometry;
    }

    void TableGeometry::RecalculateRows(std::size_t count) {
        if (!this->resolveRowStyle) {
            throw std::logic_error("Missing table row style");
        }
        std::vector<framework::grid::GridRange> ranges;
        // Номер строки данных не учитывает заголовок, её смещение учитывает.
        ranges.reserve(count);
        int y = this->headerHeight;
        for (std::size_t index = 0; index < count; ++index) {
            const auto row = excel::core::Rows::At(index);
            const int height = this->resolveRowStyle(row).height.value();
            const auto range = framework::grid::GridCompositor::st_At({ 0, y }, { 1, height }).Vertical();
            ranges.push_back(range);
            y = static_cast<int>(range.End());
        }
        this->rows = std::move(ranges);
    }

    framework::grid::GridArea TableGeometry::Bounds() const {
        if (this->headerHeight <= 0 || this->columns.empty()) {
            throw std::invalid_argument("Invalid table geometry");
        }
        const int x = this->columns.front().offset;
        const int width = st_Extent(this->columns, x);
        const int height = this->headerHeight + st_Extent(this->rows, this->headerHeight);
        return framework::grid::GridCompositor::st_At({ x, 0 }, { width, height });
    }

    int TableGeometry::st_Extent(std::span<const framework::grid::GridRange> ranges, int origin) {
        auto end = std::int64_t{ origin };
        for (const auto& range : ranges) {
            if (range.size <= 0 || range.offset < end || !std::in_range<int>(range.End())) {
                throw std::invalid_argument("Invalid or overlapping table ranges");
            }
            end = range.End();
        }
        if (!std::in_range<int>(end - origin)) {
            throw std::overflow_error("Table extent overflow");
        }
        return static_cast<int>(end - origin);
    }
}