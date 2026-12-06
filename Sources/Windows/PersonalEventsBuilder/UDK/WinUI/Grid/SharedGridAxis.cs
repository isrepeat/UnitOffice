using System.Collections.Generic;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid {
    public sealed class SharedGridAxis : GridAxis {
        public int? Origin {
            get => (int?)this.GetValue(st_OriginProperty);
            set => this.SetValue(st_OriginProperty, value);
        }

        public static readonly DependencyProperty st_OriginProperty = DependencyProperty.Register(
            nameof(Origin), typeof(int?), typeof(SharedGridAxis),
            new PropertyMetadata(null, (sender, _) => ((SharedGridAxis)sender).NotifyChanged()));

        private readonly Dictionary<FrameworkElement, Controls.GridCanvas> columns = new();
        private readonly Dictionary<FrameworkElement, Controls.GridCanvas> rows = new();

        internal void Attach(FrameworkElement surface, Controls.GridCanvas canvas, Orientation orientation) {
            this.GetSurfaces(orientation)[surface] = canvas;
        }

        internal void Detach(FrameworkElement surface, Orientation orientation) {
            this.GetSurfaces(orientation).Remove(surface);
        }

        private Dictionary<FrameworkElement, Controls.GridCanvas> GetSurfaces(Orientation orientation) {
            if (orientation == Orientation.Horizontal) {
                return this.columns;
            }
            return this.rows;
        }

        internal double? GetLocalZero(FrameworkElement surface, Orientation orientation) {
            var surfaces = this.GetSurfaces(orientation);
            if (surface.XamlRoot is null) {
                return null;
            }

            // Для поверхностей одного окна ищем ближайшего общего визуального предка.
            DependencyObject? ancestor = surface;
            int? first = null;
            foreach (var (other, canvas) in surfaces) {
                if (other.XamlRoot != surface.XamlRoot) {
                    continue;
                }
                // Без явного Origin используем самое раннее локальное начало участников.
                if (this.Origin is null && canvas.GridLayoutData is { } layout) {
                    var bounds = layout.ContentBounds.IsEmpty ? layout.GridBounds : layout.ContentBounds;
                    int start = orientation == Orientation.Horizontal ? bounds.X : bounds.Y;
                    if (!bounds.IsEmpty && (first is null || start < first.Value)) {
                        first = start;
                    }
                }
                while (ancestor is not null && !st_Contains(ancestor, other)) {
                    ancestor = VisualTreeHelper.GetParent(ancestor);
                }
            }
            int? origin = this.Origin ?? first;
            if (origin is null || ancestor is not UIElement host) {
                return null;
            }

            var offset = surface.TransformToVisual(host).TransformPoint(new Point());
            double position = orientation == Orientation.Horizontal ? offset.X : offset.Y;
            return -(double)origin.Value * this.Step - position;
        }

        private static bool st_Contains(DependencyObject ancestor, DependencyObject surface) {
            for (DependencyObject? node = surface; node is not null; node = VisualTreeHelper.GetParent(node)) {
                if (node == ancestor) {
                    return true;
                }
            }
            return false;
        }
    }
}