using System;
using System.ComponentModel;
using System.Collections.Generic;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion :
        UserControl,
        INotifyPropertyChanged,
        UDK.IDisposableBase {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public GridTableData? Table { get; private set; }

        private GridTableCell? activeGridTableCell;
        private WinRt.IPresentedTable? nt_presentedTable;
        private readonly List<GridTableCell> realizedCells;
        private readonly UDK.WinUI.Animations.FrameAnimator frameAnimator;

        public GridTableRegion() {
            this.realizedCells = new List<GridTableCell>();
            this.InitializeComponent();
            this.frameAnimator = new UDK.WinUI.Animations.FrameAnimator(this.SelectionFrame);
            this.DataContextChanged += (_, args) => {
                var nt_presentedTable = args.NewValue as WinRt.IPresentedTable;
                if (ReferenceEquals(this.nt_presentedTable, nt_presentedTable)) {
                    return;
                }
                this.ClearSelection();
                this.nt_presentedTable = nt_presentedTable;
                this.Table = nt_presentedTable == null ? null : new GridTableData(nt_presentedTable);
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Table)));
            };
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.ClearSelection();
            foreach (var gridTableCell in this.realizedCells) {
                this.Unsubscribe(gridTableCell);
            }
            this.realizedCells.Clear();
            ((UDK.IDisposableBase)this.frameAnimator).Dispose();
        }

        //
        // Internal
        //
        internal IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets(int x, int y) {
            foreach (GridTableCell gridTableCell in this.realizedCells) {
                if (gridTableCell.DataContext is GridTableCellData gridTableCellData) {
                    var bounds = gridTableCellData.Bounds;
                    gridTableCell.NavigationBounds = new UDK.WinUI.Grid.GridArea(x + bounds.X, y + bounds.Y, bounds.Width, bounds.Height);
                    yield return gridTableCell;
                }
            }
        }

        private void OnCellLoaded(object sender, RoutedEventArgs args) {
            var gridTableCell = (GridTableCell)sender;
            this.realizedCells.Add(gridTableCell);
            gridTableCell.Activated += this.OnCellActivated;
            gridTableCell.Deactivated += this.OnCellDeactivated;
        }

        private void OnCellUnloaded(object sender, RoutedEventArgs args) {
            var gridTableCell = (GridTableCell)sender;
            this.Unsubscribe(gridTableCell);
            this.realizedCells.Remove(gridTableCell);
        }

        private void Unsubscribe(GridTableCell gridTableCell) {
            gridTableCell.Deactivated -= this.OnCellDeactivated;
            gridTableCell.Activated -= this.OnCellActivated;
            if (this.activeGridTableCell == gridTableCell) {
                this.ClearSelection();
            }
        }

        private void OnCellActivated(object? sender, EventArgs args) {
            if (this.activeGridTableCell == null) {
                this.RowsControl.LayoutUpdated += this.OnRowsLayoutUpdated;
            }
            this.activeGridTableCell = (GridTableCell)sender!;
            this.UpdateSelection(true);
        }

        private void OnCellDeactivated(object? sender, EventArgs args) {
            // Навигатор активирует новую ячейку до деактивации предыдущей.
            if (ReferenceEquals(sender, this.activeGridTableCell)) {
                this.ClearSelection();
            }
        }

        private void ClearSelection() {
            if (this.activeGridTableCell != null) {
                this.RowsControl.LayoutUpdated -= this.OnRowsLayoutUpdated;
                this.activeGridTableCell = null;
                this.frameAnimator.Hide();
            }
        }

        private void OnRowsLayoutUpdated(object? sender, object args) {
            this.UpdateSelection(false);
        }

        private void UpdateSelection(bool animate) {
            // Контейнер включает и ячейки, и дополнительные сведения под ними.
            if (this.activeGridTableCell?.DataContext is not GridTableCellData gridTableCellData ||
                this.RowsControl.ContainerFromItem(gridTableCellData.Row) is not FrameworkElement rowContainer) {
                this.frameAnimator.Hide();
                return;
            }

            var bounds = new Rect(0, 0, rowContainer.ActualWidth, rowContainer.ActualHeight);
            var rowBounds = rowContainer.TransformToVisual(this.SelectionLayer).TransformBounds(bounds);
            this.frameAnimator.MoveTo(rowBounds, animate);
        }
    }
}