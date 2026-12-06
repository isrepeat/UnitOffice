using System;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

namespace UDK.WinUI.Grid {
    public sealed class ColumnScrollBehavior : Layout.IScrollBehavior {
        //
        // IScrollBehavior
        //
        public IDisposable Attach(ScrollViewer viewer) {
            return new Connection(this.Axis ?? throw new InvalidOperationException("Column axis is required."), viewer);
        }

        public GridAxis? Axis { get; set; }

        private sealed class Connection : Layout.IHorizontalScrollConnection {
            //
            // IHorizontalScrollConnection
            //
            public ScrollBar HorizontalBar { get; } = new ScrollBar {
                Orientation = Orientation.Horizontal,
                IndicatorMode = ScrollingIndicatorMode.MouseIndicator,
                Visibility = Visibility.Collapsed,
            };

            //
            // IDisposable
            //
            public void Dispose() {
                this.content.PointerWheelChanged -= this.OnWheel;
                this.viewer.LayoutUpdated -= this.OnLayoutUpdated;
                this.gridAxis.Changed -= this.Update;
                this.HorizontalBar.Scroll -= this.OnScroll;
                this.gridAxis.SetColumnOrigin(null, 0);
                this.HorizontalBar.Visibility = Visibility.Collapsed;
                this.viewer.HorizontalScrollMode = this.previousMode;
                this.viewer.HorizontalScrollBarVisibility = this.previousVisibility;
            }

            private int offset;
            private int wheelRemainder;
            private readonly GridAxis gridAxis;
            private readonly ScrollMode previousMode;
            private readonly ScrollViewer viewer;
            private readonly FrameworkElement content;
            private readonly ScrollBarVisibility previousVisibility;

            public Connection(GridAxis gridAxis, ScrollViewer viewer) {
                this.gridAxis = gridAxis;
                this.viewer = viewer;
                this.content = (FrameworkElement)viewer.Content;
                this.previousMode = viewer.HorizontalScrollMode;
                this.previousVisibility = viewer.HorizontalScrollBarVisibility;
                viewer.HorizontalScrollMode = ScrollMode.Disabled;
                viewer.HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled;
                this.content.PointerWheelChanged += this.OnWheel;
                viewer.LayoutUpdated += this.OnLayoutUpdated;
                gridAxis.Changed += this.Update;
                this.HorizontalBar.Scroll += this.OnScroll;
                this.Update();
            }

            private void OnLayoutUpdated(object? sender, object args) {
                this.Update();
            }

            private void Update() {
                if (this.gridAxis.Range is not { } range || this.content.ActualWidth <= 0) {
                    return;
                }

                // Нулевое смещение совмещает центр Primary с серединой общего окна.
                double step = this.gridAxis.Step;
                double center = range.CenterWidth > 0 ? range.CenterColumn + range.CenterWidth / 2.0 : range.FirstColumn + range.Count / 2.0;
                var viewport = this.gridAxis.GetColumnViewport(this.content);
                double halfWindow = viewport.Width / (2 * step);
                int first = (int)Math.Ceiling(center - halfWindow);
                int end = (int)Math.Floor(center + halfWindow);

                // Диапазон полосы включает все столбцы обеих секций и исходное положение.
                int minimum = Math.Min(0, range.FirstColumn - first);
                int maximum = Math.Max(0, range.FirstColumn + range.Count - end);
                this.offset = Math.Clamp(this.offset, minimum, maximum);
                this.HorizontalBar.Minimum = minimum;
                this.HorizontalBar.Maximum = maximum;
                this.HorizontalBar.ViewportSize = Math.Max(1, end - first);
                this.HorizontalBar.LargeChange = this.HorizontalBar.ViewportSize;
                this.HorizontalBar.SmallChange = 1;
                this.HorizontalBar.Value = this.offset;
                this.HorizontalBar.Visibility = maximum > minimum ? Visibility.Visible : Visibility.Collapsed;
                this.gridAxis.SetColumnOrigin(this.content, viewport.Left + (halfWindow - center - this.offset) * step);
            }

            private void OnScroll(object sender, ScrollEventArgs args) {
                this.offset = (int)Math.Round(args.NewValue);
                this.Update();
            }

            private void OnWheel(object sender, PointerRoutedEventArgs args) {
                if (args.KeyModifiers != VirtualKeyModifiers.Shift || this.HorizontalBar.Visibility != Visibility.Visible) {
                    this.wheelRemainder = 0;
                    return;
                }
                var pointer = args.GetCurrentPoint(this.content).Properties;
                this.wheelRemainder += pointer.IsHorizontalMouseWheel ? pointer.MouseWheelDelta : -pointer.MouseWheelDelta;
                this.offset += this.wheelRemainder / 120;
                this.wheelRemainder %= 120;
                this.Update();
                args.Handled = true;
            }
        }
    }
}