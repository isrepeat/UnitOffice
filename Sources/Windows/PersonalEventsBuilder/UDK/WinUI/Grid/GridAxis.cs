using System;
using System.Collections.Generic;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid {
    public sealed class GridAxis : DependencyObject {
        public double Step {
            get => (double)this.GetValue(st_StepProperty);
            set {
                if (!double.IsFinite(value) || value < 8) {
                    throw new ArgumentOutOfRangeException(nameof(value));
                }
                this.SetValue(st_StepProperty, value);
            }
        }
        public static readonly DependencyProperty st_StepProperty = DependencyProperty.Register(
            nameof(Step),
            typeof(double),
            typeof(GridAxis),
            new PropertyMetadata(48.0, (sender, _) => {
                ((GridAxis)sender).Changed?.Invoke();
            })
        );

        private ColumnRange? columnRange;
        public ColumnRange? Range {
            get => this.columnRange;
            set {
                if (!Nullable.Equals(this.columnRange, value)) {
                    this.columnRange = value;
                    this.Changed?.Invoke();
                }
            }
        }

        internal FrameworkElement? ColumnContainer { get; private set; }

        private double columnOrigin;
        internal event Action? Changed;

        private readonly HashSet<FrameworkElement> rows = new HashSet<FrameworkElement>();
        private readonly HashSet<FrameworkElement> columns = new HashSet<FrameworkElement>();

        internal (double Left, double Width) GetColumnViewport(FrameworkElement container) {
            double first = double.PositiveInfinity;
            double end = double.NegativeInfinity;
            foreach (var surface in this.columns) {
                if (surface.ActualWidth <= 0 || !st_Contains(container, surface)) {
                    continue;
                }
                double left = surface.TransformToVisual(container).TransformPoint(new Point(0, 0)).X;
                first = Math.Min(first, left);
                end = Math.Max(end, left + surface.ActualWidth);
            }
            if (end > first) {
                return (first, end - first);
            }
            return (0, container.ActualWidth);
        }

        internal void SetColumnOrigin(FrameworkElement? container, double origin) {
            if (this.ColumnContainer != container || this.columnOrigin != origin) {
                this.ColumnContainer = container;
                this.columnOrigin = origin;
                this.Changed?.Invoke();
            }
        }

        internal void Attach(FrameworkElement surface, Orientation orientation) {
            if (orientation == Orientation.Horizontal) {
                this.columns.Add(surface);
            } else {
                this.rows.Add(surface);
            }
        }

        internal void Detach(FrameworkElement surface, Orientation orientation) {
            if (orientation == Orientation.Horizontal) {
                this.columns.Remove(surface);
            } else {
                this.rows.Remove(surface);
            }
        }

        internal double GetStart(FrameworkElement surface, Orientation orientation, double preferred) {
            if (orientation == Orientation.Horizontal && this.ColumnContainer is { } host && host.XamlRoot == surface.XamlRoot && surface.IsLoaded) {
                return this.columnOrigin - surface.TransformToVisual(host).TransformPoint(new Point(0, 0)).X;
            }
            var participants = orientation == Orientation.Horizontal ? this.columns : this.rows;
            if (participants.Count < 2) {
                return preferred;
            }

            // Находим общий визуальный контейнер участников этой оси в текущем окне.
            DependencyObject? ancestor = surface;
            bool shared = false;
            foreach (var other in participants) {
                if (other == surface || other.XamlRoot != surface.XamlRoot || other.XamlRoot is null) {
                    continue;
                }
                shared = true;
                while (ancestor is not null && !st_Contains(ancestor, other)) {
                    ancestor = VisualTreeHelper.GetParent(ancestor);
                }
            }
            if (!shared || ancestor is not FrameworkElement container) {
                return preferred;
            }

            // У столбцов центральная линия движется вместе с серединой контейнера. Строки отсчитываем от верха.
            var point = surface.TransformToVisual(container).TransformPoint(new Point(0, 0));
            double offset = orientation == Orientation.Horizontal ? point.X : point.Y;
            double origin = orientation == Orientation.Horizontal ? container.ActualWidth / 2 : 0;

            // Выбираем ближайшее к желаемому началу деление и возвращаем его в координатах поверхности.
            double division = Math.Round((offset + preferred - origin) / this.Step);
            return origin + division * this.Step - offset;
        }

        private static bool st_Contains(DependencyObject ancestor, DependencyObject descendant) {
            for (DependencyObject? node = descendant; node is not null; node = VisualTreeHelper.GetParent(node)) {
                if (node == ancestor) {
                    return true;
                }
            }
            return false;
        }
    }
}