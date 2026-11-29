using System;
using System.Diagnostics;
using Windows.UI.ViewManagement;
using Windows.Foundation;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid.Controls {
    public sealed partial class GridFocusFrame : UserControl {
        public GridNavigation? Navigation { get; set; }

        private Rect startRect;
        private Rect currentRect;
        private bool isScheduled;
        private GridCanvas? gridCanvas;
        private GridAddress? gridAddress;
        private readonly Stopwatch stopwatch = new();
        private readonly UISettings uiSettings = new();

        public GridFocusFrame() {
            this.InitializeComponent();
            this.Loaded += (_, _) => {
                if (this.Navigation is { } navigation) {
                    navigation.FrameChanged += this.Schedule;
                    this.LayoutUpdated += this.OnLayoutUpdated;
                    this.Schedule();
                }
            };
            this.Unloaded += (_, _) => {
                if (this.Navigation is { } navigation) {
                    navigation.FrameChanged -= this.Schedule;
                }
                this.LayoutUpdated -= this.OnLayoutUpdated;
                this.StopRendering();
                this.Opacity = 0;
                this.stopwatch.Reset();
            };
        }

        private void OnLayoutUpdated(object? sender, object args) => this.Schedule();

        private void Schedule() {
            if (!this.isScheduled) {
                this.isScheduled = true;
                CompositionTarget.Rendering += this.OnRendering;
            }
        }

        private void StopRendering() {
            CompositionTarget.Rendering -= this.OnRendering;
            this.isScheduled = false;
        }

        private void OnRendering(object? sender, object args) {
            this.UpdateFrame();
            if (!this.stopwatch.IsRunning) {
                this.StopRendering();
            }
        }

        private void UpdateFrame() {
            var selected = this.Navigation?.ActiveSurface;
            if (this.Parent is not Canvas layer || selected?.FrameBounds(layer) is not { } target) {
                this.Opacity = 0;
                this.stopwatch.Reset();
                return;
            }

            // При повторном нажатии продолжаем движение из фактического положения рамки.
            if ((this.gridCanvas != selected || this.gridAddress != selected.ActiveAddress) && this.Opacity > 0 && this.uiSettings.AnimationsEnabled) {
                this.startRect = this.currentRect;
                this.stopwatch.Restart();
                this.Schedule();
            }
            this.gridCanvas = selected;
            this.gridAddress = selected.ActiveAddress;
            if (this.stopwatch.IsRunning) {
                double progress = Math.Min(1, this.stopwatch.Elapsed.TotalMilliseconds / 150);
                double remaining = Math.Pow(1 - progress, 3);
                target = new Rect(target.X + (this.startRect.X - target.X) * remaining, target.Y + (this.startRect.Y - target.Y) * remaining,
                    target.Width + (this.startRect.Width - target.Width) * remaining, target.Height + (this.startRect.Height - target.Height) * remaining);
                if (progress >= 1) {
                    this.stopwatch.Reset();
                }
            }
            if (this.Opacity == 0 || !this.currentRect.Equals(target)) {
                this.currentRect = target;
                Canvas.SetLeft(this, target.X);
                Canvas.SetTop(this, target.Y);
                this.Width = target.Width;
                this.Height = target.Height;
                this.Opacity = 1;
            }
        }
    }
}