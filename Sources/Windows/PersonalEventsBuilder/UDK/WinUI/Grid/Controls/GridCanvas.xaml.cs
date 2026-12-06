using System;
using System.Collections.Generic;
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
            if (this.columnAxis?.ColumnContainer is not null) {
                // При прокрутке по столбцам ширину окна задаёт зона, а содержимое обрезается внутри окна.
                width = 0;
            }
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
            return new Point(this.columnAxis.GetStart(this.Surface, Orientation.Horizontal, left - data.Bounds.X * this.columnAxis.Step),
                             this.rowAxis.GetStart(this.Surface, Orientation.Vertical, -data.Bounds.Y * this.rowAxis.Step));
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
            if (this.columnAxis.ColumnContainer is not null) {
                // На границах поверхности оставляем только полные деления общей оси.
                double first = left + Math.Ceiling(-left / dx) * dx;
                double end = left + Math.Floor((width - left) / dx) * dx;
                this.SurfaceClip.Rect = new Rect(first, 0, Math.Max(0, end - first), height);
            }
            for (int i = 0; i < this.Targets.Children.Count; i++) {
                var element = (FrameworkElement)this.Targets.Children[i];
                var bounds = gridLayoutData.Regions[i].Bounds;
                element.Width = bounds.Width * dx;
                element.Height = bounds.Height * dy;
                Canvas.SetLeft(element, left + bounds.X * dx);
                Canvas.SetTop(element, top + bounds.Y * dy);
            }

            // Рисуем линии в пределах доступной площади.
            int endX = gridLayoutData.Bounds.X + gridLayoutData.Bounds.Width;
            int endY = gridLayoutData.Bounds.Y + gridLayoutData.Bounds.Height;
            double right = Math.Min(width, left + endX * dx);
            double bottom = Math.Min(height, top + endY * dy);
            var lines = new GeometryGroup();
            var hidden = new List<Rect>();
            foreach (var region in gridLayoutData.Regions) {
                if (!region.ShowBackgroundGridLines && !region.Bounds.IsEmpty) {
                    var area = region.Bounds;
                    hidden.Add(new Rect(left + area.X * dx, top + area.Y * dy, area.Width * dx, area.Height * dy));
                }
            }
            hidden.Sort((first, second) => {
                return first.Top.CompareTo(second.Top);
            });
            for (int col = gridLayoutData.Bounds.X; col <= endX && left + col * dx <= right; col++) {
                double x = left + col * dx;
                st_AddVisibleLine(lines, hidden, Orientation.Vertical, x, top + gridLayoutData.Bounds.Y * dy, bottom);
            }
            hidden.Sort((first, second) => {
                return first.Left.CompareTo(second.Left);
            });
            for (int row = gridLayoutData.Bounds.Y; row <= endY && top + row * dy <= bottom; row++) {
                double y = top + row * dy;
                st_AddVisibleLine(lines, hidden, Orientation.Horizontal, y, left + gridLayoutData.Bounds.X * dx, right);
            }
            this.Lines.Data = lines;
        }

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