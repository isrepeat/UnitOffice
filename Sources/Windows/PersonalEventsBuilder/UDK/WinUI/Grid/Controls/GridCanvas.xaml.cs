using System;
using System.Collections.Generic;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Shapes;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridCanvas : UserControl, UDK.IDisposableBase {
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
            new PropertyMetadata(null, st_OnTemplateChanged));

        public DataTemplateSelector? RegionTemplateSelector {
            get => (DataTemplateSelector?)this.GetValue(RegionTemplateSelectorProperty);
            set => this.SetValue(RegionTemplateSelectorProperty, value);
        }
        public static readonly DependencyProperty RegionTemplateSelectorProperty = DependencyProperty.Register(
            nameof(RegionTemplateSelector), typeof(DataTemplateSelector), typeof(GridCanvas),
            new PropertyMetadata(null, st_OnTemplateChanged));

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

        public GridSectionBase? Section {
            get => (GridSectionBase?)this.GetValue(SectionProperty);
            set => this.SetValue(SectionProperty, value);
        }
        public static readonly DependencyProperty SectionProperty = DependencyProperty.Register(
            nameof(Section), typeof(GridSectionBase), typeof(GridCanvas), new PropertyMetadata(null, (sender, args) => {
                var gridCanvas = (GridCanvas)sender;
                if (gridCanvas.IsLoaded && !((UDK.IDisposableBase)gridCanvas).IsDisposed) {
                    gridCanvas.ObserveSection((GridSectionBase?)args.NewValue);
                }
            }));

        private GridSectionBase? observedSection;
        public int GridLayoutDataCache { get; set; } = 1;

        private readonly LinkedList<(GridLayoutData Layout, Canvas Layer)> cachedLayoutLayers = new();
        private Canvas? activeLayer;

        private GridComposition? composition;
        private GridAxesDesc? observedAxesDesc;
        private GridAxis? rowAxis;
        private GridAxis? columnAxis;

        private double? sharedZeroX;
        private double? sharedZeroY;

        public GridCanvas() {
            this.InitializeComponent();
            this.Loaded += this.OnLoaded;
            this.Unloaded += this.OnUnloaded;
            this.GridAxesDesc = new GridAxesDesc();
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.DetachLoadedHandlers();
            this.Unloaded -= this.OnUnloaded;
            this.Loaded -= this.OnLoaded;

            this.ClearRegions();
            this.Lines.Data = null;
#if DEBUG
            this.DebugOverlay.Children.Clear();
#endif
        }

        //
        // Internal
        //
        internal IEnumerable<(GridArea Bounds, FrameworkElement Element)> GetRealizedRegions() {
            if (this.GridLayoutData is { } gridLayoutData && this.activeLayer is { } layer) {
                for (int index = 0; index < layer.Children.Count; index++) {
                    yield return (gridLayoutData.Regions[index].Bounds, (FrameworkElement)layer.Children[index]);
                }
            }
        }

        protected override Size MeasureOverride(Size availableSize) {
            base.MeasureOverride(availableSize);
            var bounds = this.GridLayoutData?.ContentBounds ?? default;
            double width = bounds.Width * (this.columnAxis?.Step ?? 0);
            double height = bounds.Height * (this.rowAxis?.Step ?? 0);
            if (!bounds.IsEmpty && this.sharedZeroX is double zeroX) {
                width = Math.Max(0, zeroX + (bounds.X + bounds.Width) * this.columnAxis!.Step);
            }
            if (!bounds.IsEmpty && this.sharedZeroY is double zeroY) {
                height = Math.Max(0, zeroY + (bounds.Y + bounds.Height) * this.rowAxis!.Step);
            }
            return new Size(Math.Min(availableSize.Width, width), Math.Min(availableSize.Height, height));
        }

        private void OnLoaded(object sender, RoutedEventArgs args) {
            this.ObserveSection(this.Section);
            this.Surface.SizeChanged += this.OnSurfaceSizeChanged;
        }

        private void OnUnloaded(object sender, RoutedEventArgs args) {
            this.DetachLoadedHandlers();
            this.UpdateLayoutSize();
        }

        private void DetachLoadedHandlers() {
            this.Surface.SizeChanged -= this.OnSurfaceSizeChanged;
            this.DetachSection();
        }

        private void OnSurfaceSizeChanged(object sender, SizeChangedEventArgs args) {
            this.Draw();
        }

        private void ObserveSection(GridSectionBase? section) {
            this.DetachSection();
            this.observedSection = section;
            if (section != null) {
                section.CompositionChanged += this.UpdateComposition;
            }
            this.AttachComposition();
        }

        private void DetachSection() {
            this.DetachComposition();
            if (this.observedSection != null) {
                this.observedSection.CompositionChanged -= this.UpdateComposition;
            }
            this.observedSection = null;
        }

        private void UpdateComposition() {
            this.DetachComposition();
            this.AttachComposition();
        }

        private void AttachComposition() {
            this.composition = this.observedSection?.Composition;
            this.composition?.Register(this);
            this.AttachAxesDesc(this.GridAxesDesc);
        }

        private void ObserveAxesDesc() {
            if (!((UDK.IDisposableBase)this).IsDisposed) {
                this.ObserveAxesDesc(this.IsLoaded ? this.GridAxesDesc : null);
            }
        }

        private void DetachComposition() {
            this.DetachAxesDesc();
            this.composition?.Unregister(this);
            this.composition = null;
        }

        private void DetachAxesDesc() {
            this.DetachAxes();
            if (this.observedAxesDesc is { } previous) {
                previous.AxesChanged -= this.ObserveAxes;
            }
            this.observedAxesDesc = null;
        }

        private void ObserveAxesDesc(GridAxesDesc? axesDesc) {
            this.DetachAxesDesc();
            this.AttachAxesDesc(axesDesc);
        }

        private void AttachAxesDesc(GridAxesDesc? axesDesc) {
            this.observedAxesDesc = axesDesc;
            if (axesDesc is not null) {
                axesDesc.AxesChanged += this.ObserveAxes;
            }
            this.AttachAxes();
        }

        private void DetachAxes() {
            // При замене осей или выгрузке сетки исключаем её Canvas из расчёта общего начала прежних осей.
            if (this.columnAxis is SharedGridAxis || this.rowAxis is SharedGridAxis) {
                this.Surface.LayoutUpdated -= this.OnSurfaceLayoutUpdated;
            }
            if (this.rowAxis is SharedGridAxis previousRowAxis) {
                previousRowAxis.Detach(this.Surface, Orientation.Vertical);
            }
            if (this.columnAxis is SharedGridAxis previousColumnAxis) {
                previousColumnAxis.Detach(this.Surface, Orientation.Horizontal);
            }
            if (this.rowAxis is not null && this.columnAxis is not null) {
                this.columnAxis.Changed -= this.UpdateLayoutSize;
                this.rowAxis.Changed -= this.UpdateLayoutSize;
            }
            this.columnAxis = null;
            this.rowAxis = null;
            this.sharedZeroX = null;
            this.sharedZeroY = null;
        }

        private void ObserveAxes() {
            this.DetachAxes();
            this.AttachAxes();
        }

        private void AttachAxes() {
            this.rowAxis = this.observedAxesDesc == null ? null : this.observedSection?.RowAxis ?? this.composition?.RowAxis ?? this.observedAxesDesc.RowAxis;
            this.columnAxis = this.observedAxesDesc == null ? null : this.composition?.ColumnAxis ?? this.observedAxesDesc.ColumnAxis;
            if (this.rowAxis is not null && this.columnAxis is not null) {
                this.rowAxis.Changed += this.UpdateLayoutSize;
                this.columnAxis.Changed += this.UpdateLayoutSize;
            }

            // Surface — Canvas, в координатах которого рисуются регионы. По зарегистрированным Canvas общая ось
            // находит их общего предка и переводит положение нулевой линии в координаты каждой сетки.
            if (this.columnAxis is SharedGridAxis newColumnAxis) {
                newColumnAxis.Attach(this.Surface, this, Orientation.Horizontal);
            }
            if (this.rowAxis is SharedGridAxis newRowAxis) {
                newRowAxis.Attach(this.Surface, this, Orientation.Vertical);
            }

            // Сплиттер может сдвинуть Surface внутри общего предка даже при неизменном шаге оси.
            if (this.columnAxis is SharedGridAxis || this.rowAxis is SharedGridAxis) {
                this.Surface.LayoutUpdated += this.OnSurfaceLayoutUpdated;
            }
            this.UpdateLayoutSize();
        }

        private void OnSurfaceLayoutUpdated(object? sender, object args) {
            double? x = null;
            if (this.columnAxis is SharedGridAxis sharedColumnAxis) {
                x = sharedColumnAxis.GetLocalZero(this.Surface, Orientation.Horizontal);
            }
            double? y = null;
            if (this.rowAxis is SharedGridAxis sharedRowAxis) {
                y = sharedRowAxis.GetLocalZero(this.Surface, Orientation.Vertical);
            }
            if (x != this.sharedZeroX || y != this.sharedZeroY) {
                this.sharedZeroX = x;
                this.sharedZeroY = y;
                this.UpdateLayoutSize();
            }
        }

        private void ClearRegions() {
            this.activeLayer = null;
            while (this.cachedLayoutLayers.Last is { } oldest) {
                this.RemoveLayer(oldest);
            }
        }

        private void RemoveLayer(LinkedListNode<(GridLayoutData Layout, Canvas Layer)> node) {
            this.cachedLayoutLayers.Remove(node);
            this.Targets.Children.Remove(node.Value.Layer);
            foreach (var element in node.Value.Layer.Children) {
                if (element is IDisposable disposable) {
                    disposable.Dispose();
                }
            }
        }

        private static bool CanExtendLayer(GridLayoutData current, GridLayoutData next) {
            if (current.Regions.Count == 0 || current.Regions.Count >= next.Regions.Count) {
                return false;
            }
            for (int index = 0; index < current.Regions.Count; index++) {
                var data = current.Regions[index].Data;
                if (data == null || !ReferenceEquals(data, next.Regions[index].Data)) {
                    return false;
                }
            }
            return true;
        }

        private static void st_OnTemplateChanged(DependencyObject sender, DependencyPropertyChangedEventArgs args) {
            var canvas = (GridCanvas)sender;
            canvas.ClearRegions();
            canvas.RebuildRegions();
        }

        private void RebuildRegions() {
            if (((UDK.IDisposableBase)this).IsDisposed) {
                return;
            }
            var previous = this.cachedLayoutLayers.First;
            if (this.GridLayoutData is { } next && previous != null && previous.Value.Layer == this.activeLayer
                && CanExtendLayer(previous.Value.Layout, next)) {
                previous.Value = (next, previous.Value.Layer);
            } else if (this.activeLayer != null) {
                this.activeLayer.Visibility = Visibility.Collapsed;
                this.activeLayer = null;
            }
            if (this.GridLayoutData is { } gridLayoutData && (this.RegionTemplate != null || this.RegionTemplateSelector != null)) {
                var node = this.cachedLayoutLayers.First;
                while (node != null && !ReferenceEquals(node.Value.Layout, gridLayoutData)) {
                    node = node.Next;
                }
                if (node == null) {
                    var layer = new Canvas();
                    this.Targets.Children.Add(layer);
                    node = this.cachedLayoutLayers.AddFirst((gridLayoutData, layer));
                } else {
                    this.cachedLayoutLayers.Remove(node);
                    this.cachedLayoutLayers.AddFirst(node);
                }
                this.activeLayer = node.Value.Layer;
                for (int index = this.activeLayer.Children.Count; index < gridLayoutData.Regions.Count; index++) {
                    var data = gridLayoutData.Regions[index].Data;
                    var template = this.RegionTemplateSelector?.SelectTemplate(data) ?? this.RegionTemplate;
                    var element = template?.LoadContent() as FrameworkElement
                        ?? throw new InvalidOperationException("RegionTemplate must create a FrameworkElement.");
                    element.DataContext = data;
                    this.activeLayer.Children.Add(element);
                }
                this.activeLayer.Visibility = Visibility.Visible;
            }
            // Текущий слой находится в начале списка. При нехватке места удаляем самый давно показанный.
            while (this.cachedLayoutLayers.Count > Math.Max(1, this.GridLayoutDataCache)) {
                this.RemoveLayer(this.cachedLayoutLayers.Last!);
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
            var origin = gridLayoutData.ContentBounds.IsEmpty ? gridLayoutData.GridBounds : gridLayoutData.ContentBounds;
            double zeroX = this.sharedZeroX ?? -origin.X * dx;
            double zeroY = this.sharedZeroY ?? -origin.Y * dy;
            for (int i = 0; i < (this.activeLayer?.Children.Count ?? 0); i++) {
                var element = (FrameworkElement)this.activeLayer!.Children[i];
                var bounds = gridLayoutData.Regions[i].Bounds;
                element.Width = bounds.Width * dx;
                element.Height = bounds.Height * dy;
                Canvas.SetLeft(element, zeroX + bounds.X * dx);
                Canvas.SetTop(element, zeroY + bounds.Y * dy);
            }

            // Рисуем линии в пределах доступной площади.
            var grid = gridLayoutData.GridBounds;
            int startColumn = Math.Max(grid.X, (int)Math.Ceiling(-zeroX / dx));
            int startRow = Math.Max(grid.Y, (int)Math.Ceiling(-zeroY / dy));
            double left = Math.Max(0, zeroX + grid.X * dx);
            double top = Math.Max(0, zeroY + grid.Y * dy);
            double right = Math.Min(width, zeroX + (grid.X + grid.Width) * dx);
            double bottom = Math.Min(height, zeroY + (grid.Y + grid.Height) * dy);
            if (right <= left || bottom <= top) {
                return;
            }
            var lines = new GeometryGroup();
            var hidden = new List<Rect>();
            foreach (var region in gridLayoutData.Regions) {
                if (!region.Presentation.ShowBackgroundGridLines && !region.Bounds.IsEmpty) {
                    var area = region.Bounds;
                    hidden.Add(new Rect(zeroX + area.X * dx, zeroY + area.Y * dy, area.Width * dx, area.Height * dy));
                }
            }
            hidden.Sort((first, second) => {
                return first.Top.CompareTo(second.Top);
            });
            for (int col = startColumn; zeroX + col * dx <= right; col++) {
                double x = zeroX + col * dx;
                st_AddVisibleLine(lines, hidden, Orientation.Vertical, x, top, bottom);
            }
            hidden.Sort((first, second) => {
                return first.Left.CompareTo(second.Left);
            });
            for (int row = startRow; zeroY + row * dy <= bottom; row++) {
                double y = zeroY + row * dy;
                st_AddVisibleLine(lines, hidden, Orientation.Horizontal, y, left, right);
            }
            this.Lines.Data = lines;
#if DEBUG
            if (this.ShowDebugLayer) {
                this.DrawDebugOverlay(gridLayoutData, zeroX, zeroY, dx, dy, new Rect(left, top, right - left, bottom - top));
            }
#endif
        }

#if DEBUG
        private void DrawDebugOverlay(GridLayoutData layout, double zeroX, double zeroY, double dx, double dy, Rect visibleGrid) {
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
                Canvas.SetLeft(highlight, zeroX + area.X * dx);
                Canvas.SetTop(highlight, zeroY + area.Y * dy);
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
                Canvas.SetLeft(outline, zeroX + contentBounds.X * dx);
                Canvas.SetTop(outline, zeroY + contentBounds.Y * dy);
                this.DebugOverlay.Children.Add(outline);
            }

            // В общей угловой ячейке обеих осей достаточно одной подписи.
            int firstX = (int)Math.Floor((visibleGrid.Left - zeroX) / dx);
            int firstY = (int)Math.Floor((visibleGrid.Top - zeroY) / dy);
            this.AddCoordinateLabel($"({firstX};{firstY})", visibleGrid.Left, visibleGrid.Top);
            for (int col = 1; zeroX + (firstX + col) * dx < visibleGrid.Right; col++) {
                this.AddCoordinateLabel((firstX + col).ToString(), zeroX + (firstX + col) * dx, visibleGrid.Top);
            }
            for (int row = 1; zeroY + (firstY + row) * dy < visibleGrid.Bottom; row++) {
                this.AddCoordinateLabel((firstY + row).ToString(), visibleGrid.Left, zeroY + (firstY + row) * dy);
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