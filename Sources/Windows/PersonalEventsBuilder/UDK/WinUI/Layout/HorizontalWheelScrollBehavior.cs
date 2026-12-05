using System;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout {
    public sealed class HorizontalWheelScrollBehavior : IScrollBehavior {
        //
        // IScrollBehavior
        //
        public IDisposable Attach(ScrollViewer viewer) {
            return new Connection(viewer);
        }

        private sealed class Connection : IDisposable {
            private readonly UIElement content;
            private readonly ScrollViewer viewer;

            public Connection(ScrollViewer viewer) {
                this.viewer = viewer;
                // Обрабатываем колесо на содержимом до штатной обработки в ScrollViewer.
                this.content = (UIElement)viewer.Content;
                this.content.PointerWheelChanged += this.OnWheel;
            }

            //
            // IDisposable
            //
            public void Dispose() {
                this.content.PointerWheelChanged -= this.OnWheel;
            }

            private void OnWheel(object sender, PointerRoutedEventArgs args) {
                if (args.KeyModifiers != VirtualKeyModifiers.Shift || this.viewer.ScrollableWidth <= 0) {
                    return;
                }
                var pointer = args.GetCurrentPoint(this.content).Properties;
                // Одно деление колеса (120 единиц) сдвигает содержимое на 48 пикселей XAML.
                int delta = pointer.IsHorizontalMouseWheel ? pointer.MouseWheelDelta : -pointer.MouseWheelDelta;
                double offset = this.viewer.HorizontalOffset + delta * (48.0 / 120);
                offset = Math.Clamp(offset, 0, this.viewer.ScrollableWidth);
                this.viewer.ChangeView(offset, null, null, disableAnimation: false);
                args.Handled = true;
            }
        }
    }
}