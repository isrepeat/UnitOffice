using System;
using System.Collections.Generic;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Shapes;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridCanvas : UserControl {
        public GridAxesDesc? GridAxesDesc {
            get => (GridAxesDesc?)this.GetValue(st_GridAxesDescProperty);
            set => this.SetValue(st_GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty st_GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc),
            typeof(GridAxesDesc),
            typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).ObserveAxesDesc())
        );

        public GridLayoutData? GridLayoutData {
            get => (GridLayoutData?)this.GetValue(st_GridLayoutDataProperty);
            set => this.SetValue(st_GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty st_GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData), typeof(GridLayoutData), typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).RebuildRegions()));

        public DataTemplate? RegionTemplate {
            get => (DataTemplate?)this.GetValue(st_RegionTemplateProperty);
            set => this.SetValue(st_RegionTemplateProperty, value);
        }
        public static readonly DependencyProperty st_RegionTemplateProperty = DependencyProperty.Register(
            nameof(RegionTemplate), typeof(DataTemplate), typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).RebuildRegions()));

        public Visibility GridLinesVisibility {
            get => this.Lines.Visibility;
            set => this.Lines.Visibility = value;
        }

        public bool ShowDebugLayer {
            get => (bool)this.GetValue(st_ShowDebugLayerProperty);
            set => this.SetValue(st_ShowDebugLayerProperty, value);
        }
        public static readonly DependencyProperty st_ShowDebugLayerProperty = DependencyProperty.Register(
            nameof(ShowDebugLayer), typeof(bool), typeof(GridCanvas),
            new PropertyMetadata(false, (sender, _) => ((GridCanvas)sender).Draw()));

        private GridAxesDesc? observedAxesDesc;
        private GridAxis? rowAxis;
        private GridAxis? columnAxis;

        public GridCanvas() {
            this.InitializeComponent();
            this.Loaded += (_, _) => this.ObserveAxesDesc();
            this.Unloaded += (_, _) => this.ObserveAxesDesc(null);
            this.Surface.SizeChanged += (_, _) => this.Draw();
            this.GridAxesDesc = new GridAxesDesc();
        }

        protected override Size MeasureOverride(Size availableSize) {
            base.MeasureOverride(availableSize);
            var bounds = this.GridLayoutData?.ContentBounds ?? default;
            double width = bounds.Width * (this.columnAxis?.Step ?? 0);
            double height = bounds.Height * (this.rowAxis?.Step ?? 0);
            return new Size(Math.Min(availableSize.Width, width), Math.Min(availableSize.Height, height));
        }

        private void ObserveAxesDesc() => this.ObserveAxesDesc(this.IsLoaded ? this.GridAxesDesc : null);

        private void ObserveAxesDesc(GridAxesDesc? axesDesc) {
            if (this.observedAxesDesc is { } previous) {
                previous.AxesChanged -= this.ObserveAxes;
            }
            this.observedAxesDesc = axesDesc;
            if (axesDesc is not null) {
                axesDesc.AxesChanged += this.ObserveAxes;
            }
            this.ObserveAxes();
        }

        private void ObserveAxes() {
            if (this.rowAxis is not null && this.columnAxis is not null) {
                this.rowAxis.Changed -= this.UpdateLayoutSize;
                this.columnAxis.Changed -= this.UpdateLayoutSize;
            }
            this.rowAxis = this.observedAxesDesc?.RowAxis;
            this.columnAxis = this.observedAxesDesc?.ColumnAxis;
            if (this.rowAxis is not null && this.columnAxis is not null) {
                this.rowAxis.Changed += this.UpdateLayoutSize;
                this.columnAxis.Changed += this.UpdateLayoutSize;
            }
            this.UpdateLayoutSize();
        }

        private void RebuildRegions() {
            this.Targets.Children.Clear();
            if (this.GridLayoutData is { } gridLayoutData && this.RegionTemplate is { } template) {
                foreach (var region in gridLayoutData.Regions) {
                    var element = template.LoadContent() as FrameworkElement
                        ?? throw new InvalidOperationException("RegionTemplate must create a FrameworkElement.");
                    element.DataContext = region.Content;
                    this.Targets.Children.Add(element);
                }
            }
            this.UpdateLayoutSize();
        }

        private void UpdateLayoutSize() {
            this.InvalidateMeasure();
            this.Draw();
        }

        private void Draw() {
            double width = this.Surface.ActualWidth;
            double height = this.Surface.ActualHeight;
            this.SurfaceClip.Rect = new Rect(0, 0, width, height);
            this.Lines.Data = null;
#if DEBUG
            this.DebugOverlay.Children.Clear();
#endif
            this.Targets.Visibility = this.observedAxesDesc is null ? Visibility.Collapsed : Visibility.Visible;
            if (this.GridLayoutData is not { } gridLayoutData || this.rowAxis is null || this.columnAxis is null) {
                return;
            }

            // Размещаем содержимое регионов по координатам сетки.
            double dx = this.columnAxis.Step;
            double dy = this.rowAxis.Step;
            // Начало окна совпадает с верхним левым углом содержимого.
            var origin = gridLayoutData.ContentBounds.IsEmpty ? gridLayoutData.GridBounds : gridLayoutData.ContentBounds;
            int firstX = origin.X;
            int firstY = origin.Y;
            for (int i = 0; i < this.Targets.Children.Count; i++) {
                var element = (FrameworkElement)this.Targets.Children[i];
                var bounds = gridLayoutData.Regions[i].Bounds;
                element.Width = bounds.Width * dx;
                element.Height = bounds.Height * dy;
                Canvas.SetLeft(element, (bounds.X - firstX) * dx);
                Canvas.SetTop(element, (bounds.Y - firstY) * dy);
            }

            // Рисуем линии в пределах доступной площади.
            var grid = gridLayoutData.GridBounds;
            int startColumn = Math.Max(0, grid.X - firstX);
            int startRow = Math.Max(0, grid.Y - firstY);
            double left = startColumn * dx;
            double top = startRow * dy;
            double right = Math.Min(width, (grid.X - firstX + grid.Width) * dx);
            double bottom = Math.Min(height, (grid.Y - firstY + grid.Height) * dy);
            if (right <= left || bottom <= top) {
                return;
            }
            var lines = new GeometryGroup();
            var hidden = new List<Rect>();
            foreach (var region in gridLayoutData.Regions) {
                if (!region.ShowBackgroundGridLines && !region.Bounds.IsEmpty) {
                    var area = region.Bounds;
                    hidden.Add(new Rect((area.X - firstX) * dx, (area.Y - firstY) * dy, area.Width * dx, area.Height * dy));
                }
            }
            hidden.Sort((first, second) => {
                return first.Top.CompareTo(second.Top);
            });
            for (int col = startColumn; col * dx <= right; col++) {
                double x = col * dx;
                st_AddVisibleLine(lines, hidden, Orientation.Vertical, x, top, bottom);
            }
            hidden.Sort((first, second) => {
                return first.Left.CompareTo(second.Left);
            });
            for (int row = startRow; row * dy <= bottom; row++) {
                double y = row * dy;
                st_AddVisibleLine(lines, hidden, Orientation.Horizontal, y, left, right);
            }
            this.Lines.Data = lines;
#if DEBUG
            if (this.ShowDebugLayer) {
                this.DrawDebugOverlay(gridLayoutData, origin, dx, dy, new Rect(left, top, right - left, bottom - top));
            }
#endif
        }

#if DEBUG
        private void DrawDebugOverlay(GridLayoutData layout, GridArea origin, double dx, double dy, Rect visibleGrid) {
            foreach (var region in layout.Regions) {
                var area = region.Bounds;
                if (area.IsEmpty) {
                    continue;
                }
                var highlight = new Rectangle {
                    Width = area.Width * dx,
                    Height = area.Height * dy,
                    StrokeDashArray = new DoubleCollection { 3, 3 },
                };
                Canvas.SetLeft(highlight, (area.X - origin.X) * dx);
                Canvas.SetTop(highlight, (area.Y - origin.Y) * dy);
                this.DebugOverlay.Children.Add(highlight);
            }

            var contentBounds = layout.ContentBounds;
            if (!contentBounds.IsEmpty) {
                var outline = new Rectangle {
                    Width = contentBounds.Width * dx,
                    Height = contentBounds.Height * dy,
                    Stroke = new SolidColorBrush(Microsoft.UI.Colors.Red),
                    StrokeThickness = 2,
                    StrokeDashArray = new DoubleCollection { 4, 3 },
                };
                Canvas.SetLeft(outline, (contentBounds.X - origin.X) * dx);
                Canvas.SetTop(outline, (contentBounds.Y - origin.Y) * dy);
                this.DebugOverlay.Children.Add(outline);
            }

            // В общей угловой ячейке обеих осей достаточно одной подписи.
            int firstX = Math.Max(origin.X, layout.GridBounds.X);
            int firstY = Math.Max(origin.Y, layout.GridBounds.Y);
            this.AddCoordinateLabel($"({firstX};{firstY})", visibleGrid.Left, visibleGrid.Top);
            for (int col = 1; visibleGrid.Left + col * dx < visibleGrid.Right; col++) {
                this.AddCoordinateLabel((firstX + col).ToString(), visibleGrid.Left + col * dx, visibleGrid.Top);
            }
            for (int row = 1; visibleGrid.Top + row * dy < visibleGrid.Bottom; row++) {
                this.AddCoordinateLabel((firstY + row).ToString(), visibleGrid.Left, visibleGrid.Top + row * dy);
            }
        }

        private void AddCoordinateLabel(string text, double left, double top) {
            var label = new TextBlock {
                Text = text,
            };
            Canvas.SetLeft(label, left + 3);
            Canvas.SetTop(label, top + 1);
            this.DebugOverlay.Children.Add(label);
        }
#endif

        // Добавляет видимые части одной фоновой линии. Прямоугольники в hidden должны идти
        // по ходу линии: сверху вниз для вертикали, слева направо для горизонтали.
        private static void st_AddVisibleLine(GeometryGroup lines, List<Rect> hidden, Orientation orientation, double position, double start, double end) {
            bool vertical = orientation == Orientation.Vertical;
            // start отмечает начало ещё не обработанной части линии.
            foreach (var area in hidden) {
                if (position < (vertical ? area.Left : area.Top) || position > (vertical ? area.Right : area.Bottom)) {
                    continue;
                }
                double before = Math.Min(end, vertical ? area.Top : area.Left);
                if (before > start) {
                    st_AddSegment(lines, orientation, position, start, before);
                }
                // Пропускаем скрытый участок. При перекрытии регионов start движется только вперёд.
                start = Math.Max(start, vertical ? area.Bottom : area.Right);
                if (start >= end) {
                    return;
                }
            }
            if (start < end) {
                st_AddSegment(lines, orientation, position, start, end);
            }
        }

        // Добавляет один отрезок в геометрию сетки. У вертикали position задаёт X, а start и end — координаты Y.
        // У горизонтали фиксирована Y, а начало и конец задаются по X.
        private static void st_AddSegment(GeometryGroup lines, Orientation orientation, double position, double start, double end) {
            bool vertical = orientation == Orientation.Vertical;
            lines.Children.Add(new LineGeometry {
                StartPoint = vertical ? new Point(position, start) : new Point(start, position),
                EndPoint = vertical ? new Point(position, end) : new Point(end, position),
            });
        }
    }
}