using System;

using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts {
    // Для элементов ItemsControl воспроизводит размещение Grid по одной оси:
    // делит ширину или высоту пропорционально весам, как размеры 3* и 2* в Grid.
    public sealed class WeightedStackPanel : Panel, UDK.IDisposableBase {
        public Orientation Orientation { get; set; }

        //
        // FrameworkElement
        //
        protected override Size MeasureOverride(Size availableSize) {
            // Измеряем элементы с учётом их весов и вычисляем требуемый размер панели.
            bool horizontal = this.Orientation == Orientation.Horizontal;
            double available = horizontal ? availableSize.Width : availableSize.Height;
            double step = available / Math.Max(1, this.TotalUnits());
            double desiredStep = 0;
            double cross = 0;
            foreach (var child in this.Children) {
                int units = st_Units(child);
                child.Measure(horizontal ? new Size(step * units, availableSize.Height) : new Size(availableSize.Width, step * units));
                var desired = child.DesiredSize;
                desiredStep = Math.Max(desiredStep, (horizontal ? desired.Width : desired.Height) / units);
                cross = Math.Max(cross, horizontal ? desired.Height : desired.Width);
            }
            double length = double.IsFinite(available) ? available : desiredStep * this.TotalUnits();
            return horizontal ? new Size(length, cross) : new Size(cross, length);
        }

        protected override Size ArrangeOverride(Size finalSize) {
            // Делим длину панели пропорционально весам и размещаем элементы по порядку вдоль выбранной оси.
            bool horizontal = this.Orientation == Orientation.Horizontal;
            double step = (horizontal ? finalSize.Width : finalSize.Height) / Math.Max(1, this.TotalUnits());
            int start = 0;
            foreach (var child in this.Children) {
                int units = st_Units(child);
                start = st_Offset(child) ?? start;
                child.Arrange(horizontal
                    ? new Rect(start * step, 0, units * step, finalSize.Height)
                    : new Rect(0, start * step, finalSize.Width, units * step));
                start += units;
            }
            return finalSize;
        }

        private int TotalUnits() {
            int total = 0;
            foreach (var child in this.Children) {
                total = (st_Offset(child) ?? total) + st_Units(child);
            }
            return total;
        }

        private static int? st_Offset(UIElement child) {
            return child is ContentPresenter { Content: UDK.WinUI.Layout.IWeightedTrack track } ? track.Offset : null;
        }

        private static int st_Units(UIElement child) {
            return child is ContentPresenter { Content: UDK.WinUI.Layout.IWeightedTrack track } ? track.Units : 1;
        }
    }
}