using System.ComponentModel;
using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion : UserControl, INotifyPropertyChanged, UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public IReadOnlyList<GridTableRowData> Rows { get; private set; } = [];

        private WinRt.IPresentedTable? nt_presentedTable;
        private readonly List<GridTableCell> realizedCells = [];

        public GridTableRegion() {
            this.InitializeComponent();
            this.DataContextChanged += (_, args) => {
                var nt_presentedTable = args.NewValue as WinRt.IPresentedTable;
                if (ReferenceEquals(this.nt_presentedTable, nt_presentedTable)) {
                    return;
                }
                this.nt_presentedTable = nt_presentedTable;
                this.Rows = nt_presentedTable == null ? [] : GridTableRowData.FromTable(nt_presentedTable);
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Rows)));
            };
        }

        internal IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets(int x, int y) {
            foreach (GridTableCell gridTableCell in this.realizedCells) {
                if (gridTableCell.DataContext is GridTableCellData gridTableCellData) {
                    var bounds = gridTableCellData.Bounds;
                    gridTableCell.NavigationBounds = new UDK.WinUI.Grid.GridArea(x + bounds.X, y + bounds.Y, bounds.Width, bounds.Height);
                    yield return gridTableCell;
                }
            }
        }

        internal GridTableRowData? FindDataRow(GridTableCellData cell) {
            foreach (var row in this.Rows) {
                if (!row.IsHeader && System.Linq.Enumerable.Contains(row.Cells, cell)) {
                    return row;
                }
            }
            return null;
        }

        private void OnRowFocusChanged(object sender, RoutedEventArgs args) {
            var row = (Grid)sender;
            if (row.DataContext is GridTableRowData rowData) {
                var focused = FocusManager.GetFocusedElement(row.XamlRoot) as GridTableCell;
                rowData.IsActive = focused?.DataContext is GridTableCellData cell && System.Linq.Enumerable.Contains(rowData.Cells, cell);
            }
        }

        private void OnCellLoaded(object sender, RoutedEventArgs args) {
            this.realizedCells.Add((GridTableCell)sender);
        }

        private void OnCellUnloaded(object sender, RoutedEventArgs args) {
            this.realizedCells.Remove((GridTableCell)sender);
        }
    }
}