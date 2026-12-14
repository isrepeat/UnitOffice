using System;
using System.Numerics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Hosting;
using Microsoft.UI.Composition;

namespace UDK.WinUI.Animations {
    public sealed class FrameAnimator : UDK.IDisposableBase {
        private readonly FrameworkElement frameElement;

        private Rect? destination;
        private readonly UISettings settings;
        private readonly CompositionPropertySet geometry;
        private readonly Vector4KeyFrameAnimation transition;

        public FrameAnimator(FrameworkElement frameElement) {
            this.frameElement = frameElement;
            this.settings = new UISettings();
            ElementCompositionPreview.SetIsTranslationEnabled(frameElement, true);
            var visual = ElementCompositionPreview.GetElementVisual(frameElement);
            var compositor = visual.Compositor;

            // Положение и масштаб следуют за одной анимируемой областью.
            this.geometry = compositor.CreatePropertySet();
            this.geometry.InsertVector4("Bounds", new Vector4(0, 0, 1, 1));
            this.geometry.InsertVector2("Size", Vector2.One);
            using var position = compositor.CreateExpressionAnimation("Vector3(frame.Bounds.X, frame.Bounds.Y, 0)");
            position.SetReferenceParameter("frame", this.geometry);
            visual.StartAnimation("Translation", position);
            using var scale = compositor.CreateExpressionAnimation("Vector3(frame.Bounds.Z / frame.Size.X, frame.Bounds.W / frame.Size.Y, 1)");
            scale.SetReferenceParameter("frame", this.geometry);
            visual.StartAnimation("Scale", scale);

            // При смене цели продолжаем движение из текущего положения.
            this.transition = compositor.CreateVector4KeyFrameAnimation();
            this.transition.Duration = TimeSpan.FromMilliseconds(150);
            this.transition.StopBehavior = AnimationStopBehavior.LeaveCurrentValue;
            this.transition.InsertExpressionKeyFrame(0, "this.StartingValue");
            using var easing = compositor.CreateCubicBezierEasingFunction(new Vector2(0.33f, 1), new Vector2(0.67f, 1));
            this.transition.InsertExpressionKeyFrame(1, "destination", easing);
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.Hide();
            var visual = ElementCompositionPreview.GetElementVisual(this.frameElement);
            visual.StopAnimation("Scale");
            visual.StopAnimation("Translation");
            this.transition.Dispose();
            this.geometry.Dispose();
        }

        //
        // API
        //
        public void MoveTo(Rect bounds, bool animate) {
            if (bounds.Width <= 0 || bounds.Height <= 0) {
                this.Hide();
                return;
            }
            if (Nullable.Equals(this.destination, bounds)) {
                return;
            }

            var end = new Vector4((float)bounds.X, (float)bounds.Y, (float)bounds.Width, (float)bounds.Height);
            this.geometry.StopAnimation("Bounds");
            this.frameElement.Width = bounds.Width;
            this.frameElement.Height = bounds.Height;
            this.geometry.InsertVector2("Size", new Vector2(end.Z, end.W));
            if (animate && this.destination.HasValue && this.settings.AnimationsEnabled) {
                this.transition.SetVector4Parameter("destination", end);
                this.geometry.StartAnimation("Bounds", this.transition);
            } else {
                this.geometry.InsertVector4("Bounds", end);
            }
            this.destination = bounds;
            this.frameElement.Visibility = Visibility.Visible;
        }

        public void Hide() {
            this.geometry.StopAnimation("Bounds");
            this.destination = null;
            this.frameElement.Visibility = Visibility.Collapsed;
        }
    }
}