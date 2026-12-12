using System.Collections.Generic;
using System.ComponentModel;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableRowData : INotifyPropertyChanged, ITableTrack {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        //
        // ITableTrack
        //
        public int Units { get; }

        public bool IsEven { get; }

        private bool isActive;
        public bool IsActive {
            get => this.isActive;
            internal set {
                if (this.isActive == value) {
                    return;
                }
                this.isActive = value;
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.IsActive)));
            }
        }

        public int SourceIndex { get; private init; } = -1;
        public bool IsHeader => this.Source is null;
        public bool HasExtensions => this.Extensions.Count != 0;
        public GridLength ExtensionHeight { get; }
        public WinRt.ITableRow? Source { get; }
        public IReadOnlyList<MetadataGroup> Extensions { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }

        private GridTableRowData(int y, int units, IReadOnlyList<int> widths, IReadOnlyList<string> values, WinRt.ITableRow? source, bool isEven = false) {
            this.Units = units;
            this.Source = source;
            this.IsEven = isEven;
            this.Extensions = MetadataGroup.st_FromRow(source);
            this.ExtensionHeight = new GridLength(this.HasExtensions ? 1 : 0, GridUnitType.Star);
            var cells = new GridTableCellData[widths.Count];
            int x = 0;
            for (int column = 0; column < cells.Length; column++) {
                var gridArea = new UDK.WinUI.Grid.GridArea(x, y, widths[column], units);
                cells[column] = new GridTableCellData(values[column], gridArea, source is null);
                x += widths[column];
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
                titles[column] = Localization.UiStrings.st_Get(table.GetColumn(column).Title);
            }
            rows[0] = new GridTableRowData(0, heights[0], widths, titles, null);
            int y = heights[0];
            for (int row = 0; row < table.RowCount; row++) {
                var source = table.GetRow(row);
                rows[row + 1] = new GridTableRowData(y, heights[row + 1], widths, source.Values, source, (row + 1) % 2 == 0) { SourceIndex = row };
                y += heights[row + 1];
            }
            return rows;
        }
    }
}