using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion :
        UserControl,
        UDK.WinUI.Grid.INotifyGridRegionChanged,
        UDK.WinUI.Grid.IGridNavigationTarget,
        UDK.WinUI.Grid.IGridViewportContent {
        //
        // INotifyGridRegionChanged
        //
        public event EventHandler? RegionChanged;

        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds => this.Region?.Bounds ?? default;

        public TableRegionData? Region {
            get => (TableRegionData?)this.GetValue(RegionProperty);
            set => this.SetValue(RegionProperty, value);
        }
        public static readonly DependencyProperty RegionProperty = DependencyProperty.Register(
            nameof(Region),
            typeof(TableRegionData),
            typeof(GridTableRegion),
            new PropertyMetadata(null, (sender, _) => ((GridTableRegion)sender).OnRegionChanged())
        );

        private UDK.WinUI.Grid.GridArea visibleArea;
        public GridTableRegion() {
            this.InitializeComponent();
        }

        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridAddress FocusAddress(UDK.WinUI.Grid.GridAddress gridAddress) {
            return gridAddress;
        }

        public UDK.WinUI.Grid.GridArea FocusArea(UDK.WinUI.Grid.GridAddress gridAddress) {
            return new(gridAddress.Column, gridAddress.Row, 1, 1);
        }

        public FrameworkElement? FocusElement(UDK.WinUI.Grid.GridAddress gridAddress) {
            if (!this.visibleArea.Contains(gridAddress)) {
                return null;
            }
            int index = (gridAddress.Row - this.visibleArea.Row) * this.visibleArea.Width + gridAddress.Column - this.visibleArea.Column;
            return (FrameworkElement)this.Cells.Children[index];
        }

        public void SetActiveAddress(UDK.WinUI.Grid.GridAddress? gridAddress) {
        }

        //
        // IGridViewportContent
        //
        public void ArrangeCells(UDK.WinUI.Grid.GridArea gridArea, double width, double height) {
            if (gridArea.IsEmpty || this.Region is not { } tableRegionData) {
                this.Cells.Children.Clear();
                this.visibleArea = default;
                return;
            }

            if (this.visibleArea != gridArea) {
                this.UpdateVisibleCells(
                    tableRegionData.Table,
                    new UDK.WinUI.Grid.GridArea(
                        gridArea.Column - this.Bounds.Column,
                        gridArea.Row - this.Bounds.Row,
                        gridArea.Width,
                        gridArea.Height
                    )
                );
                this.visibleArea = gridArea;
            }

            int index = 0;
            for (int row = gridArea.Row; row < gridArea.Bottom; row++) {
                for (int column = gridArea.Column; column < gridArea.Right; column++) {
                    var cell = (GridTableCell)this.Cells.Children[index++];
                    cell.Width = width;
                    cell.Height = height;
                    Canvas.SetLeft(cell, (column - this.Bounds.Column) * width);
                    Canvas.SetTop(cell, (row - this.Bounds.Row) * height);
                }
            }
        }

        private void OnRegionChanged() {
            this.Cells.Children.Clear();
            this.visibleArea = default;
            this.RegionChanged?.Invoke(this, EventArgs.Empty);
        }

        private void UpdateVisibleCells(WinRt.ITable nt_table, UDK.WinUI.Grid.GridArea gridArea) {
            int firstDataRow = System.Math.Max(1, gridArea.Row);
            var nt_values = nt_table.ReadRange(firstDataRow - 1, gridArea.Column, gridArea.Bottom - firstDataRow, gridArea.Width);
            int index = 0;
            for (int row = gridArea.Row; row < gridArea.Bottom; row++) {
                for (int column = gridArea.Column; column < gridArea.Right; column++) {
                    if (index == this.Cells.Children.Count) {
                        this.Cells.Children.Add(new GridTableCell());
                    }
                    var cell = (GridTableCell)this.Cells.Children[index++];
                    cell.Text = row == 0
                        ? nt_table.GetColumn(column).Title
                        : nt_values[(row - firstDataRow) * gridArea.Width + column - gridArea.Column];
                }
            }

            while (this.Cells.Children.Count > index) {
                this.Cells.Children.RemoveAt(this.Cells.Children.Count - 1);
            }
        }
    }
}