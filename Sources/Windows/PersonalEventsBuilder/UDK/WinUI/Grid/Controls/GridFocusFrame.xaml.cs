using System;
using System.Numerics;

using Windows.Foundation;
using Windows.UI.ViewManagement;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Composition;
using Microsoft.UI.Xaml.Hosting;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridFocusFrame : UserControl, UDK.IDisposibleBase {
        private Rect? destination;
        private bool animate;
        private ScrollViewer? viewport;
        private FrameworkElement? target;
        private readonly UISettings settings = new UISettings();
        private readonly CompositionPropertySet geometry;
        private readonly Vector4KeyFrameAnimation transition;

        public GridFocusFrame() {
            this.InitializeComponent();
            ElementCompositionPreview.SetIsTranslationEnabled(this.Frame, true);
            var visual = ElementCompositionPreview.GetElementVisual(this.Frame);
            var compositor = visual.Compositor;
            this.geometry = compositor.CreatePropertySet();
            this.geometry.InsertVector4("Bounds", new Vector4(0, 0, 1, 1));
            this.geometry.InsertVector2("Size", Vector2.One);
            var position = compositor.CreateExpressionAnimation("Vector3(frame.Bounds.X, frame.Bounds.Y, 0)");
            position.SetReferenceParameter("frame", this.geometry);
            visual.StartAnimation("Translation", position);
            var scale = compositor.CreateExpressionAnimation("Vector3(frame.Bounds.Z / frame.Size.X, frame.Bounds.W / frame.Size.Y, 1)");
            scale.SetReferenceParameter("frame", this.geometry);
            visual.StartAnimation("Scale", scale);

            this.transition = compositor.CreateVector4KeyFrameAnimation();
            this.transition.Duration = TimeSpan.FromMilliseconds(150);
            this.transition.StopBehavior = AnimationStopBehavior.LeaveCurrentValue;
            this.transition.InsertExpressionKeyFrame(0, "this.StartingValue");
            var easing = compositor.CreateCubicBezierEasingFunction(new Vector2(0.33f, 1), new Vector2(0.67f, 1));
            this.transition.InsertExpressionKeyFrame(1, "destination", easing);
            this.Unloaded += (_, _) => {
                this.Follow(null);
            };
        }

        internal void Follow(FrameworkElement? target) {
            if (this.target == target) {
                return;
            }
            if (this.viewport != null) {
                this.viewport.ViewChanged -= this.OnViewChanged;
            }
            if (this.target != null) {
                this.target.Unloaded -= this.OnTargetUnloaded;
                this.target.LayoutUpdated -= this.OnLayoutUpdated;
            }

            this.target = target;
            this.viewport = null;
            if (target == null) {
                this.geometry.StopAnimation("Bounds");
                this.destination = null;
                this.Frame.Visibility = Visibility.Collapsed;
                return;
            }
            target.LayoutUpdated += this.OnLayoutUpdated;
            target.Unloaded += this.OnTargetUnloaded;
            for (var parent = VisualTreeHelper.GetParent(target); parent != null; parent = VisualTreeHelper.GetParent(parent)) {
                if (parent is ScrollViewer scrollViewer) {
                    this.viewport = scrollViewer;
                    scrollViewer.ViewChanged += this.OnViewChanged;
                    break;
                }
            }
            this.animate = this.destination.HasValue && this.settings.AnimationsEnabled;
            this.UpdateBounds();
        }

        private void OnTargetUnloaded(object sender, RoutedEventArgs args) {
            this.Follow(null);
        }

        private void OnLayoutUpdated(object? sender, object args) {
            this.UpdateBounds();
        }

        private void OnViewChanged(object? sender, ScrollViewerViewChangedEventArgs args) {
            this.UpdateBounds();
        }

        private void UpdateBounds() {
            if (this.target == null || this.Layer.XamlRoot == null || this.target.XamlRoot != this.Layer.XamlRoot ||
                this.target.ActualWidth <= 0 || this.target.ActualHeight <= 0) {
                this.Frame.Visibility = Visibility.Collapsed;
                this.destination = null;
                this.geometry.StopAnimation("Bounds");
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
            if (Nullable.Equals(this.destination, end)) {
                this.animate = false;
                return;
            }

            var bounds = new Vector4((float)end.X, (float)end.Y, (float)end.Width, (float)end.Height);
            this.geometry.StopAnimation("Bounds");
            this.Frame.Width = end.Width;
            this.Frame.Height = end.Height;
            this.geometry.InsertVector2("Size", new Vector2(bounds.Z, bounds.W));
            if (this.animate && this.destination.HasValue) {
                this.transition.SetVector4Parameter("destination", bounds);
                this.geometry.StartAnimation("Bounds", this.transition);
            } else {
                this.geometry.InsertVector4("Bounds", bounds);
            }
            this.animate = false;
            this.destination = end;
            this.Frame.Visibility = Visibility.Visible;
        }
    }
}