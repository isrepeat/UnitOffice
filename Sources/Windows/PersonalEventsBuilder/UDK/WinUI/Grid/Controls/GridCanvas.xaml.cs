using System;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridCanvas : UserControl {
        public GridLayout? GridLayout {
            get => (GridLayout?)this.GetValue(GridLayoutProperty);
            set => this.SetValue(GridLayoutProperty, value);
        }
        public static readonly DependencyProperty GridLayoutProperty = DependencyProperty.Register(
            nameof(GridLayout),
            typeof(GridLayout),
            typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).ObserveLayout())
        );

        public GridLayoutData? Source {
            get => (GridLayoutData?)this.GetValue(SourceProperty);
            set => this.SetValue(SourceProperty, value);
        }
        public static readonly DependencyProperty SourceProperty = DependencyProperty.Register(
            nameof(Source), typeof(GridLayoutData), typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).RebuildRegions()));

        public DataTemplate? ItemTemplate {
            get => (DataTemplate?)this.GetValue(ItemTemplateProperty);
            set => this.SetValue(ItemTemplateProperty, value);
        }
        public static readonly DependencyProperty ItemTemplateProperty = DependencyProperty.Register(
            nameof(ItemTemplate), typeof(DataTemplate), typeof(GridCanvas),
            new PropertyMetadata(null, (sender, _) => ((GridCanvas)sender).RebuildRegions()));

        public Visibility GridLinesVisibility {
            get => this.Lines.Visibility;
            set => this.Lines.Visibility = value;
        }

        private GridLayout? observedLayout;
        private GridAxis? rows;
        private GridAxis? columns;

        public GridCanvas() {
            this.InitializeComponent();
            this.Loaded += (_, _) => this.ObserveLayout();
            this.Unloaded += (_, _) => this.ObserveLayout(null);
            this.Surface.SizeChanged += (_, _) => this.Draw();
            this.GridLayout = new GridLayout();
        }

        protected override Size MeasureOverride(Size availableSize) {
            var measured = base.MeasureOverride(availableSize);
            return new Size(measured.Width, Math.Min(availableSize.Height, (this.Source?.RowCount ?? 0) * (this.rows?.Step ?? 0)));
        }

        private void ObserveLayout() => this.ObserveLayout(this.IsLoaded ? this.GridLayout : null);

        private void ObserveLayout(GridLayout? layout) {
            if (this.observedLayout is { } previous) {
                previous.AxesChanged -= this.ObserveAxes;
            }
            this.observedLayout = layout;
            if (layout is not null) {
                layout.AxesChanged += this.ObserveAxes;
            }
            this.ObserveAxes();
        }

        private void ObserveAxes() {
            if (this.rows is not null && this.columns is not null) {
                this.rows.Changed -= this.UpdateLayoutSize;
                this.columns.Changed -= this.UpdateLayoutSize;
            }
            this.rows = this.observedLayout?.Rows;
            this.columns = this.observedLayout?.Columns;
            if (this.rows is not null && this.columns is not null) {
                this.rows.Changed += this.UpdateLayoutSize;
                this.columns.Changed += this.UpdateLayoutSize;
            }
            this.UpdateLayoutSize();
        }

        private void RebuildRegions() {
            this.Targets.Children.Clear();
            if (this.Source is { } source && this.ItemTemplate is { } template) {
                foreach (var region in source.Regions) {
                    var element = template.LoadContent() as FrameworkElement
                        ?? throw new InvalidOperationException("ItemTemplate must create a FrameworkElement.");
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
            this.Targets.Visibility = this.observedLayout is null ? Visibility.Collapsed : Visibility.Visible;
            if (this.Source is not { } source || this.rows is null || this.columns is null) {
                return;
            }

            // Размещаем содержимое регионов по координатам сетки.
            double dx = this.columns.Step;
            double dy = this.rows.Step;
            double left = Math.Max(0, (width - source.ColumnCount * dx) / 2);
            for (int i = 0; i < this.Targets.Children.Count; i++) {
                var element = (FrameworkElement)this.Targets.Children[i];
                var bounds = source.Regions[i].Bounds;
                element.Width = bounds.Width * dx;
                element.Height = bounds.Height * dy;
                Canvas.SetLeft(element, left + bounds.Column * dx);
                Canvas.SetTop(element, bounds.Row * dy);
            }

            // Рисуем линии в пределах доступной площади.
            double right = Math.Min(width, left + source.ColumnCount * dx);
            double bottom = Math.Min(height, source.RowCount * dy);
            var lines = new GeometryGroup();
            for (int col = 0; col <= source.ColumnCount && left + col * dx <= right; col++) {
                double x = left + col * dx;
                lines.Children.Add(new LineGeometry { StartPoint = new Point(x, 0), EndPoint = new Point(x, bottom) });
            }
            for (int row = 0; row <= source.RowCount && row * dy <= bottom; row++) {
                double y = row * dy;
                lines.Children.Add(new LineGeometry { StartPoint = new Point(left, y), EndPoint = new Point(right, y) });
            }
            this.Lines.Data = lines;
        }

    }
}