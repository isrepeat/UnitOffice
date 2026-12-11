using System;
using System.Diagnostics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class SectionContent : Panel, UDK.IDisposableBase {
        private bool firstFrame;
        private double from;
        private double progress;
        private double target = double.NaN;
        private double? openingHeight;
        private readonly UISettings settings = new();
        private readonly Stopwatch animation = new();
        private readonly RowDefinition row;
        private readonly FrameworkElement content;

        internal SectionContent(RowDefinition row, FrameworkElement content) {
            this.row = row;
            this.content = content;
            this.Children.Add(content);
            content.Loaded += (_, _) => this.InvalidateMeasure();
            this.Unloaded += (_, _) => this.Reset();
        }

        internal event Action? Settled;

        internal void OpenFrom(double height) {
            this.Reset();
            this.openingHeight = height;
            this.InvalidateMeasure();
        }

        protected override Size MeasureOverride(Size availableSize) {
            // Временная высота кадра не должна становиться новой целью следующего измерения.
            this.content.Measure(this.row.Height.IsAuto
                ? new Size(availableSize.Width, double.PositiveInfinity)
                : availableSize);
            var desired = this.content.DesiredSize;
            if (!this.row.Height.IsAuto || !this.settings.AnimationsEnabled) {
                this.Reset();
                return desired;
            }

            // При повторной смене режима начинаем от высоты, которую пользователь сейчас видит.
            if (this.openingHeight is { } start && !this.content.IsLoaded) {
                return new Size(desired.Width, start);
            }
            if (this.openingHeight.HasValue || this.IsLoaded && !double.IsNaN(this.target) && this.target != desired.Height) {
                this.from = this.openingHeight ?? this.ActualHeight;
                this.openingHeight = null;
                if (!this.animation.IsRunning) {
                    CompositionTarget.Rendering += this.OnFrame;
                }
                this.firstFrame = true;
                this.progress = 0;
                this.animation.Restart();
            }
            this.target = desired.Height;
            if (!this.animation.IsRunning) {
                return desired;
            }
            return new Size(desired.Width, this.target + (this.from - this.target) * Math.Pow(1 - this.progress, 3));
        }

        protected override Size ArrangeOverride(Size finalSize) {
            // Форма сразу получает свою новую раскладку, а внешняя рамка постепенно открывает её.
            double height = this.animation.IsRunning ? this.target : finalSize.Height;
            this.content.Arrange(new Rect(0, 0, finalSize.Width, height));
            return finalSize;
        }

        private void OnFrame(object? sender, object args) {
            if (this.firstFrame) {
                this.firstFrame = false;
                this.animation.Restart();
            }
            this.progress = Math.Min(1, this.animation.Elapsed.TotalMilliseconds / 180);
            if (this.progress >= 1) {
                this.StopAnimation();
                this.Settled?.Invoke();
            }
            this.InvalidateMeasure();
        }

        private void Reset() {
            this.StopAnimation();
            this.openingHeight = null;
            this.target = double.NaN;
        }

        private void StopAnimation() {
            if (this.animation.IsRunning) {
                CompositionTarget.Rendering -= this.OnFrame;
                this.animation.Reset();
            }
        }
    }
}