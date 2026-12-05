using System;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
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

        private GridAxesDesc? observedAxesDesc;
        private GridAxis? rowAxis;
        private GridAxis? columnAxis;
        private Point origin;

        public GridCanvas() {
            this.InitializeComponent();
            this.Loaded += (_, _) => this.ObserveAxesDesc();
            this.Unloaded += (_, _) => this.ObserveAxesDesc(null);
            this.Surface.SizeChanged += (_, _) => this.Draw();
            this.Surface.LayoutUpdated += (_, _) => {
                if (this.IsLoaded && this.GetOrigin() != this.origin) {
                    this.Draw();
                }
            };
            this.GridAxesDesc = new GridAxesDesc();
        }

        protected override Size MeasureOverride(Size availableSize) {
            var measured = base.MeasureOverride(availableSize);
            double width = (this.GridLayoutData?.ColumnCount ?? 0) * (this.columnAxis?.Step ?? 0);
            double height = (this.GridLayoutData?.RowCount ?? 0) * (this.rowAxis?.Step ?? 0);
            return new Size(Math.Min(availableSize.Width, Math.Max(measured.Width, width)), Math.Min(availableSize.Height, height));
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
                this.rowAxis.Detach(this.Surface, Orientation.Vertical);
                this.columnAxis.Detach(this.Surface, Orientation.Horizontal);
            }
            this.rowAxis = this.observedAxesDesc?.RowAxis;
            this.columnAxis = this.observedAxesDesc?.ColumnAxis;
            if (this.rowAxis is not null && this.columnAxis is not null) {
                this.rowAxis.Changed += this.UpdateLayoutSize;
                this.columnAxis.Changed += this.UpdateLayoutSize;
                this.rowAxis.Attach(this.Surface, Orientation.Vertical);
                this.columnAxis.Attach(this.Surface, Orientation.Horizontal);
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

        private Point GetOrigin() {
            if (this.GridLayoutData is not { } data || this.columnAxis is null || this.rowAxis is null) {
                return new Point(0, 0);
            }

            // Для центрирования делим свободную ширину поровну между левым и правым полями.
            // Если сетка шире поверхности, исходный отступ слева равен нулю.
            double left = Math.Max(0, (this.Surface.ActualWidth - data.ColumnCount * this.columnAxis.Step) / 2);

            // По вертикали отсчитываем строки от верхнего края. Общая ось уточняет начало по своему шагу.
            return new Point(this.columnAxis.GetStart(this.Surface, Orientation.Horizontal, left),
                             this.rowAxis.GetStart(this.Surface, Orientation.Vertical, 0));
        }

        private void Draw() {
            this.origin = this.GetOrigin();
            double width = this.Surface.ActualWidth;
            double height = this.Surface.ActualHeight;
            this.SurfaceClip.Rect = new Rect(0, 0, width, height);
            this.Lines.Data = null;
            this.Targets.Visibility = this.observedAxesDesc is null ? Visibility.Collapsed : Visibility.Visible;
            if (this.GridLayoutData is not { } gridLayoutData || this.rowAxis is null || this.columnAxis is null) {
                return;
            }

            // Размещаем содержимое регионов по координатам сетки.
            double dx = this.columnAxis.Step;
            double dy = this.rowAxis.Step;
            double left = this.origin.X;
            double top = this.origin.Y;
            for (int i = 0; i < this.Targets.Children.Count; i++) {
                var element = (FrameworkElement)this.Targets.Children[i];
                var bounds = gridLayoutData.Regions[i].Bounds;
                element.Width = bounds.Width * dx;
                element.Height = bounds.Height * dy;
                Canvas.SetLeft(element, left + bounds.Column * dx);
                Canvas.SetTop(element, top + bounds.Row * dy);
            }

            // Рисуем линии в пределах доступной площади.
            double right = Math.Min(width, left + gridLayoutData.ColumnCount * dx);
            double bottom = Math.Min(height, top + gridLayoutData.RowCount * dy);
            var lines = new GeometryGroup();
            for (int col = 0; col <= gridLayoutData.ColumnCount && left + col * dx <= right; col++) {
                double x = left + col * dx;
                lines.Children.Add(new LineGeometry { StartPoint = new Point(x, top), EndPoint = new Point(x, bottom) });
            }
            for (int row = 0; row <= gridLayoutData.RowCount && top + row * dy <= bottom; row++) {
                double y = top + row * dy;
                lines.Children.Add(new LineGeometry { StartPoint = new Point(left, y), EndPoint = new Point(right, y) });
            }
            this.Lines.Data = lines;
        }

    }
}