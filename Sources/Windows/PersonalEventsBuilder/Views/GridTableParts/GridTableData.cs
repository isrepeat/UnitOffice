using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableData {
        public GridLength BodyHeight { get; }
        public GridLength HeaderHeight { get; }
        public IReadOnlyList<GridTableRowData> Rows { get; }
        public IReadOnlyList<GridTableColumn> Columns { get; }

        internal GridTableData(WinRt.ITableContent nt_tableContent) {
            // Заголовки и строки используют одну геометрию столбцов.
            var nt_table = nt_tableContent.Data;
            var nt_geometry = nt_tableContent.Geometry;
            var widths = nt_geometry.ColumnWidths;
            var columns = new GridTableColumn[nt_table.ColumnCount];
            int x = 0;
            for (int i = 0; i < columns.Length; i++) {
                var title = Localization.UiStrings.st_Get(nt_table.GetColumn(i).Title);
                columns[i] = new GridTableColumn(x, widths[i], title);
                x += columns[i].Units;
            }
            this.Columns = columns;

            var heights = nt_geometry.RowHeights;
            int headerUnits = nt_geometry.HeaderHeight;
            var rows = new GridTableRowData[nt_table.RowCount];
            int y = headerUnits;
            for (int i = 0; i < rows.Length; i++) {
                rows[i] = new GridTableRowData(i, y, heights[i], columns, nt_table.GetRow(i));
                y += rows[i].Units;
            }
            this.Rows = rows;
            this.HeaderHeight = new GridLength(headerUnits, GridUnitType.Star);
            this.BodyHeight = new GridLength(y - headerUnits, GridUnitType.Star);
        }
    }
}