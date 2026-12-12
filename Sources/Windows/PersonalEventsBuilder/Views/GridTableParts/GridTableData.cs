using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableData {
        public GridLength BodyHeight { get; }
        public GridLength HeaderHeight { get; }
        public IReadOnlyList<GridTableRowData> Rows { get; }
        public IReadOnlyList<GridTableColumn> Columns { get; }

        internal GridTableData(WinRt.IPresentedTable nt_presentation) {
            // Заголовки и строки используют одну геометрию столбцов.
            var nt_table = nt_presentation.Data;
            var widths = nt_presentation.ColumnWidthsInGridUnits;
            var columns = new GridTableColumn[nt_table.ColumnCount];
            int x = 0;
            for (int i = 0; i < columns.Length; i++) {
                var title = Localization.UiStrings.st_Get(nt_table.GetColumn(i).Title);
                columns[i] = new GridTableColumn(x, widths[i], title);
                x += columns[i].Units;
            }
            this.Columns = columns;

            // В WinRT первая высота относится к шапке, а индексы данных начинаются с нуля.
            var heights = nt_presentation.RowHeightsInGridUnits;
            int headerUnits = heights[0];
            var rows = new GridTableRowData[nt_table.RowCount];
            int y = headerUnits;
            for (int i = 0; i < rows.Length; i++) {
                rows[i] = new GridTableRowData(i, y, heights[i + 1], columns, nt_table.GetRow(i));
                y += rows[i].Units;
            }
            this.Rows = rows;
            this.HeaderHeight = new GridLength(headerUnits, GridUnitType.Star);
            this.BodyHeight = new GridLength(y - headerUnits, GridUnitType.Star);
        }
    }
}