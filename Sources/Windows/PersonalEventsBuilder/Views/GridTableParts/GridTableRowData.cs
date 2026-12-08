using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableRowData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public WinRt.ITableRow? Source { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }

        private GridTableRowData(int units, IReadOnlyList<int> widths, IReadOnlyList<string> values, WinRt.ITableRow? source) {
            this.Units = units;
            this.Source = source;
            var cells = new GridTableCellData[widths.Count];
            for (int column = 0; column < cells.Length; column++) {
                cells[column] = new GridTableCellData(values[column], widths[column]);
            }
            this.Cells = cells;
        }

        internal static IReadOnlyList<GridTableRowData> FromTable(WinRt.IPresentedTable presentation) {
            var table = presentation.Data;
            var widths = presentation.ColumnWidthsInGridUnits;
            var heights = presentation.RowHeightsInGridUnits;
            var rows = new GridTableRowData[table.RowCount + 1];
            var titles = new string[table.ColumnCount];
            for (int column = 0; column < titles.Length; column++) {
                titles[column] = table.GetColumn(column).Title;
            }
            rows[0] = new GridTableRowData(heights[0], widths, titles, null);
            for (int row = 0; row < table.RowCount; row++) {
                var source = table.GetRow(row);
                rows[row + 1] = new GridTableRowData(heights[row + 1], widths, source.Values, source);
            }
            return rows;
        }
    }
}