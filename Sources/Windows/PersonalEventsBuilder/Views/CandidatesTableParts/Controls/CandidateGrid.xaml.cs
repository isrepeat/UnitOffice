using System;
using System.Linq;
using System.Collections.Generic;
using System.Diagnostics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;

namespace PersonalEventsBuilder.Views.CandidatesTableParts.Controls {
    internal sealed partial class CandidateGrid :
        UserControl,
        UDK.WinUI.Grid.INotifyGridRegionChanged,
        UDK.WinUI.Grid.IGridNavigationTarget,
        UDK.WinUI.Grid.IGridViewportContent {
        //
        // INotifyGridRegionChanged
        //
        public event System.EventHandler? RegionChanged;

        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds { get; private set; }

        public CandidateTableItem? TableItem {
            get => (CandidateTableItem?)this.GetValue(TableItemProperty);
            set => this.SetValue(TableItemProperty, value);
        }
        public static readonly DependencyProperty TableItemProperty = DependencyProperty.Register(
            nameof(TableItem), typeof(CandidateTableItem), typeof(CandidateGrid), new PropertyMetadata(null, (sender, args) => {
                var grid = (CandidateGrid)sender;
                if (args.OldValue is CandidateTableItem previous) {
                    previous.Changed -= grid.OnTableChanged;
                }
                if (args.NewValue is CandidateTableItem current) {
                    current.Changed += grid.OnTableChanged;
                }
                grid.OnTableChanged(sender, System.EventArgs.Empty);
            }));

        private int? activeRow;
        private bool rowFrameScheduled;
        private double rowHeight;
        private double columnWidth;
        private double rowFrameStart;
        private readonly Stopwatch rowFrameTimer = new();
        private readonly UISettings uiSettings = new();
        private UDK.WinUI.Grid.GridArea visibleArea;
        private readonly Stack<CandidateCell> recycledCells = new();
        private IReadOnlyList<WinRt.Model.TableColumn> columns = [];
        private readonly Dictionary<UDK.WinUI.Grid.GridAddress, CandidateCell> visibleCells = [];

        public CandidateGrid() {
            this.InitializeComponent();
            this.Unloaded += (_, _) => this.HideRowFrame();
        }

        //
        // IGridNavigationTarget
        //
        public void SetActiveAddress(UDK.WinUI.Grid.GridAddress? address) {
            if (address is { } next && this.activeRow != next.Row && this.IsLoaded &&
                this.ActiveRowFrame.Visibility == Visibility.Visible && this.uiSettings.AnimationsEnabled) {
                this.rowFrameStart = Canvas.GetTop(this.ActiveRowFrame);
                this.rowFrameTimer.Reset();
                if (!this.rowFrameScheduled) {
                    CompositionTarget.Rendering += this.OnRowFrameRendering;
                    this.rowFrameScheduled = true;
                }
            }
            this.activeRow = address?.Row;
            this.UpdateRowFrame();
            this.IsTabStop = address.HasValue;
            if (address is { } selected) {
                AutomationProperties.SetName(this, this.CellTextAt(selected));
                this.Focus(FocusState.Programmatic);
            }
        }

        public FrameworkElement? FocusElement(UDK.WinUI.Grid.GridAddress address) =>
            this.visibleCells.GetValueOrDefault(address);

        public UDK.WinUI.Grid.GridArea FocusArea(UDK.WinUI.Grid.GridAddress address) {
            int index = this.ColumnIndex(address.Column);
            var column = this.columns[index];
            return new(column.Start, address.Row, column.Span, 1);
        }

        public UDK.WinUI.Grid.GridAddress FocusAddress(UDK.WinUI.Grid.GridAddress address) =>
            new(this.FocusArea(address).Column, address.Row);

        //
        // IGridViewportContent
        //
        public void ArrangeCells(UDK.WinUI.Grid.GridArea visible, double width, double height) {
            this.visibleArea = visible;
            this.columnWidth = width;
            this.rowHeight = height;
            this.UpdateRowFrame();
            // Широкая ячейка привязана к началу столбца и остаётся видимой, даже если в окно попадает только его правый край.
            var visibleStarts = this.columns.Where(column => column.Start < visible.Right && column.Start + column.Span > visible.Column)
                .Select(column => column.Start).ToHashSet();
            // Сначала освобождаем исчезнувшие адреса, чтобы их ячейки можно было сразу использовать для новых столбцов.
            foreach (var address in this.visibleCells.Keys.Where(address => address.Row < visible.Row || address.Row >= visible.Bottom || !visibleStarts.Contains(address.Column)).ToArray()) {
                var released = this.visibleCells[address];
                this.visibleCells.Remove(address);
                this.Cells.Children.Remove(released);
                released.DataContext = null;
                this.recycledCells.Push(released);
            }
            for (int row = visible.Row; row < visible.Bottom; row++) {
                for (int column = visible.Column; column < visible.Right;) {
                    var area = this.FocusArea(new(column, row));
                    var address = new UDK.WinUI.Grid.GridAddress(area.Column, row);
                    if (!this.visibleCells.TryGetValue(address, out var cell)) {
                        // Загружаем XAML-шаблон только при нехватке готовых ячеек в пуле.
                        cell = this.recycledCells.TryPop(out var recycled) ? recycled
                            : (CandidateCell)((DataTemplate)this.Resources["CandidateCellTemplate"]).LoadContent();
                        this.visibleCells.Add(address, cell);
                        this.Cells.Children.Add(cell);
                    }
                    cell.SetContent(this.CellTextAt(address), row == this.Bounds.Row, row - this.Bounds.Row < CandidateTableItem.PlaceholderRows);
                    cell.Width = width * area.Width;
                    cell.Height = height;
                    Canvas.SetLeft(cell, (area.Column - this.Bounds.Column) * width);
                    Canvas.SetTop(cell, (row - this.Bounds.Row) * height);
                    column = area.Right;
                }
            }
        }

        private void UpdateRowFrame() {
            if (this.activeRow is not int row || row < this.visibleArea.Row || row >= this.visibleArea.Bottom || this.visibleArea.Width <= 0) {
                this.HideRowFrame();
                return;
            }
            double left = (this.visibleArea.Column - this.Bounds.Column) * this.columnWidth;
            double right = left + this.visibleArea.Width * this.columnWidth;
            double top = (row - this.Bounds.Row) * this.rowHeight;
            if (this.rowFrameScheduled) {
                double remaining = UDK.WinUI.Grid.GridFrameMotion.Remaining(this.rowFrameTimer.Elapsed);
                top += (this.rowFrameStart - top) * remaining;
                if (remaining == 0) {
                    this.StopRowAnimation();
                }
            }
            double bottom = top + this.rowHeight;
            if (this.Cells.XamlRoot is { } root && this.Cells.IsLoaded) {
                var origin = this.Cells.TransformToVisual(null).TransformPoint(new Point());
                double scale = root.RasterizationScale;
                left = SnapEdge(left, origin.X, scale);
                right = SnapEdge(right, origin.X, scale);
                if (!this.rowFrameScheduled) {
                    top = SnapEdge(top, origin.Y, scale);
                    bottom = SnapEdge(bottom, origin.Y, scale);
                }
                this.ActiveRowFrame.StrokeThickness = Math.Max(1, Math.Round(scale)) / scale;
            }
            Canvas.SetLeft(this.ActiveRowFrame, left);
            Canvas.SetTop(this.ActiveRowFrame, top);
            this.ActiveRowFrame.Width = right - left;
            this.ActiveRowFrame.Height = bottom - top;
            this.ActiveRowFrame.Visibility = Visibility.Visible;
        }

        private static double SnapEdge(double edge, double origin, double scale) =>
            Math.Round((origin + edge) * scale) / scale - origin;

        private void OnRowFrameRendering(object? sender, object args) {
            this.rowFrameTimer.Start();
            this.UpdateRowFrame();
        }

        private void StopRowAnimation() {
            if (this.rowFrameScheduled) {
                CompositionTarget.Rendering -= this.OnRowFrameRendering;
                this.rowFrameScheduled = false;
                this.rowFrameTimer.Reset();
            }
        }

        private void HideRowFrame() {
            this.StopRowAnimation();
            this.ActiveRowFrame.Visibility = Visibility.Collapsed;
        }

        private void OnTableChanged(object? sender, System.EventArgs args) {
            this.columns = this.TableItem?.Columns ?? [];
            this.Bounds = this.columns.Count == 0 ? default : new(this.columns[0].Start, 0,
                this.columns[^1].Start + this.columns[^1].Span - this.columns[0].Start, this.TableItem!.RowCount);
            this.RegionChanged?.Invoke(this, System.EventArgs.Empty);
        }

        private int ColumnIndex(int column) => Enumerable.Range(0, this.columns.Count).First(index => column < this.columns[index].Start + this.columns[index].Span);

        private string CellTextAt(UDK.WinUI.Grid.GridAddress address) {
            if (this.TableItem?.Table is not { } table) {
                return string.Empty;
            }
            int row = address.Row - this.Bounds.Row;
            int column = this.ColumnIndex(address.Column);
            if (row == 0) {
                return Localization.UiStrings.Get(this.columns[column].HeaderResourceKey);
            }
            return row > 0 && row <= table.RowCount ? table.GetText((uint)(row - 1), (uint)column) : string.Empty;
        }
    }
}