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
            var nt_columns = nt_geometry.Columns;
            var columns = new GridTableColumn[nt_table.ColumnCount];
            int origin = nt_columns.Count == 0 ? 0 : nt_columns[0].Offset;
            for (int i = 0; i < columns.Length; i++) {
                var title = Localization.UiStrings.st_Get(nt_table.GetColumn(i).Title);
                var nt_range = nt_columns[i];
                columns[i] = new GridTableColumn(nt_range.Offset - origin, nt_range.Size, title);
            }
            this.Columns = columns;

            // У строк начало области отрисовки находится под заголовком.
            var nt_rows = nt_geometry.Rows;
            int headerUnits = nt_geometry.HeaderHeight;
            var rows = new GridTableRowData[nt_table.RowCount];
            int bodyUnits = 0;
            for (int i = 0; i < rows.Length; i++) {
                var nt_range = nt_rows[i];
                rows[i] = new GridTableRowData(i, nt_range, headerUnits, columns, nt_table.GetRow(i));
                bodyUnits = nt_range.Offset + nt_range.Size - headerUnits;
            }
            this.Rows = rows;
            this.HeaderHeight = new GridLength(headerUnits, GridUnitType.Star);
            this.BodyHeight = new GridLength(bodyUnits, GridUnitType.Star);
        }
    }
}