using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridFocusFrame : UserControl, UDK.IDisposableBase {
        private ScrollViewer? viewport;
        private FrameworkElement? target;
        private readonly UDK.WinUI.Animations.FrameAnimator frameAnimator;

        public GridFocusFrame() {
            this.InitializeComponent();
            this.frameAnimator = new UDK.WinUI.Animations.FrameAnimator(this.Frame);
            this.Unloaded += this.OnUnloaded;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.Unloaded -= this.OnUnloaded;
            this.Follow(null);
            ((UDK.IDisposableBase)this.frameAnimator).Dispose();
        }

        //
        // Internal
        //
        internal void Follow(FrameworkElement? target) {
            if (this.target == target) {
                return;
            }
            if (this.viewport != null) {
                this.viewport.ViewChanged -= this.OnViewChanged;
            }
            if (this.target != null) {
                this.target.Unloaded -= this.OnUnloaded;
                this.target.LayoutUpdated -= this.OnLayoutUpdated;
            }

            this.target = target;
            this.viewport = null;
            if (target == null) {
                this.frameAnimator.Hide();
                return;
            }
            target.LayoutUpdated += this.OnLayoutUpdated;
            target.Unloaded += this.OnUnloaded;
            for (var parent = VisualTreeHelper.GetParent(target); parent != null; parent = VisualTreeHelper.GetParent(parent)) {
                if (parent is ScrollViewer scrollViewer) {
                    this.viewport = scrollViewer;
                    scrollViewer.ViewChanged += this.OnViewChanged;
                    break;
                }
            }
            this.UpdateBounds(true);
        }

        private void OnUnloaded(object sender, RoutedEventArgs args) {
            this.Follow(null);
        }

        private void OnLayoutUpdated(object? sender, object args) {
            this.UpdateBounds(false);
        }

        private void OnViewChanged(object? sender, ScrollViewerViewChangedEventArgs args) {
            this.UpdateBounds(false);
        }

        private void UpdateBounds(bool animate) {
            if (this.target == null || this.Layer.XamlRoot == null || this.target.XamlRoot != this.Layer.XamlRoot ||
                this.target.ActualWidth <= 0 || this.target.ActualHeight <= 0) {
                this.frameAnimator.Hide();
                return;
            }

            var targetBounds = new Rect(0, 0, this.target.ActualWidth, this.target.ActualHeight);
            var end = this.target.TransformToVisual(this.Layer).TransformBounds(targetBounds);
            var clip = new Rect(0, 0, this.Layer.ActualWidth, this.Layer.ActualHeight);
            if (this.viewport != null) {
                var viewportBounds = new Rect(0, 0, this.viewport.ActualWidth, this.viewport.ActualHeight);
                clip.Intersect(this.viewport.TransformToVisual(this.Layer).TransformBounds(viewportBounds));
                if (clip.IsEmpty) {
                    clip = new Rect();
                }
            }
            if (!this.ViewportClip.Rect.Equals(clip)) {
                this.ViewportClip.Rect = clip;
            }
            this.frameAnimator.MoveTo(end, animate);
        }
    }
}