using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableRowData : UDK.WinUI.Layout.IWeightedTrack {
        //
        // UDK.WinUI.Layout.IWeightedTrack
        //
        public int? Offset { get; }
        public int Units { get; }

        public int SourceIndex { get; }
        public bool IsEven => this.SourceIndex % 2 == 1;
        public bool HasExtensions => this.Extensions.Count != 0;
        public GridLength ExtensionHeight { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }
        public IReadOnlyList<MetadataGroup> Extensions { get; }

        internal GridTableRowData(int index, WinRt.GridRange nt_range, int headerUnits, IReadOnlyList<GridTableColumn> columns, WinRt.ITableRow nt_source) {
            this.Offset = nt_range.Offset - headerUnits;
            this.Units = nt_range.Size;
            this.SourceIndex = index;
            this.Extensions = MetadataGroup.st_FromRow(nt_source);
            this.ExtensionHeight = new GridLength(this.HasExtensions ? 1 : 0, GridUnitType.Star);

            var values = nt_source.Values;
            var cells = new GridTableCellData[columns.Count];
            for (int i = 0; i < columns.Count; i++) {
                var column = columns[i];
                var bounds = new UDK.WinUI.Grid.GridArea(column.X, nt_range.Offset, column.Units, this.Units);
                cells[i] = new GridTableCellData(this, values[i], bounds);
            }
            this.Cells = cells;
        }
    }
}