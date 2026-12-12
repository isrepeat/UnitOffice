using System.ComponentModel;
using System.Collections.Generic;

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

        public bool IsEven => this.SourceIndex % 2 == 1;

        public bool IsActive => this.ActiveCell != null;

        private GridTableCellData? activeCell;
        internal GridTableCellData? ActiveCell {
            get => this.activeCell;
            set {
                bool wasActive = this.IsActive;
                this.activeCell = value;
                if (wasActive != this.IsActive) {
                    this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.IsActive)));
                }
            }
        }

        public int SourceIndex { get; }
        public bool HasExtensions => this.Extensions.Count != 0;
        public GridLength ExtensionHeight { get; }
        public IReadOnlyList<MetadataGroup> Extensions { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }

        internal GridTableRowData(int index, int y, int units, IReadOnlyList<GridTableColumn> columns, WinRt.ITableRow nt_source) {
            this.Units = units;
            this.SourceIndex = index;
            this.Extensions = MetadataGroup.st_FromRow(nt_source);
            this.ExtensionHeight = new GridLength(this.HasExtensions ? 1 : 0, GridUnitType.Star);

            var values = nt_source.Values;
            var cells = new GridTableCellData[columns.Count];
            for (int i = 0; i < columns.Count; i++) {
                var column = columns[i];
                var bounds = new UDK.WinUI.Grid.GridArea(column.X, y, column.Units, units);
                cells[i] = new GridTableCellData(this, values[i], bounds);
            }
            this.Cells = cells;
        }
    }
}