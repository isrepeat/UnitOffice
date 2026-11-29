using System;
using System.Diagnostics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class SectionExpansion {
        private bool measureOnLoad;
        private double to;
        private double from;
        private GridLength expandedHeight;
        private readonly Zone zone;
        private readonly Border frame;
        private readonly Action updateSeparators;
        private readonly UIElement content;
        private readonly Stopwatch animation = new();
        private readonly RowDefinition row;

        internal SectionExpansion(Zone zone, Border frame, RowDefinition row, Action updateSeparators) {
            this.zone = zone;
            this.frame = frame;
            this.content = frame.Child;
            this.row = row;
            this.updateSeparators = updateSeparators;
            this.expandedHeight = row.Height;
            zone.RegisterPropertyChangedCallback(Zone.IsExpandedProperty, (_, _) => this.Start());
            frame.Unloaded += (_, _) => {
                if (this.animation.IsRunning) {
                    this.Finish();
                }
            };
            if (!zone.IsExpanded) {
                this.Finish();
                updateSeparators();
            }
        }

        private void Start() {
            if (!this.zone.IsExpanded && !this.animation.IsRunning) {
                this.expandedHeight = this.row.Height;
            }
            this.from = this.frame.Visibility == Visibility.Collapsed ? 0 : this.row.ActualHeight;
            this.frame.Visibility = Visibility.Visible;
            this.frame.Child = this.content;
            this.row.MinHeight = 0;
            this.to = 0;
            this.measureOnLoad = this.zone.IsExpanded && !this.expandedHeight.IsAbsolute;
            if (this.zone.IsExpanded && this.expandedHeight.IsAbsolute) {
                this.to = Math.Clamp(this.expandedHeight.Value, this.zone.MinSize, this.zone.MaxSize);
            }
            this.updateSeparators();
            if (!this.frame.IsLoaded || !new UISettings().AnimationsEnabled) {
                this.Finish();
                return;
            }
            if (!this.animation.IsRunning) {
                CompositionTarget.Rendering += this.OnFrame;
            }
            this.row.Height = new GridLength(this.from);
            this.animation.Restart();
        }

        private void OnFrame(object? sender, object args) {
            // После возврата в дерево дочерние сетки подключают оси в Loaded.
            // Измеряем полную высоту перед первым шагом анимации.
            if (this.measureOnLoad) {
                if (this.content is FrameworkElement element && !element.IsLoaded) {
                    return;
                }
                this.content.Measure(new Size(((FrameworkElement)this.frame.Parent).ActualWidth, double.PositiveInfinity));
                this.to = Math.Clamp(this.content.DesiredSize.Height, this.zone.MinSize, this.zone.MaxSize);
                this.measureOnLoad = false;
                this.animation.Restart();
            }
            double progress = Math.Min(1, this.animation.Elapsed.TotalMilliseconds / 180);
            this.row.Height = new GridLength(this.to + (this.from - this.to) * Math.Pow(1 - progress, 3));
            if (progress >= 1) {
                this.Finish();
            }
        }

        private void Finish() {
            CompositionTarget.Rendering -= this.OnFrame;
            this.animation.Reset();
            this.frame.Visibility = this.zone.IsExpanded ? Visibility.Visible : Visibility.Collapsed;
            this.frame.Child = this.zone.IsExpanded ? this.content : null;
            this.row.MinHeight = this.zone.IsExpanded ? this.zone.MinSize : 0;
            this.row.Height = this.zone.IsExpanded ? this.expandedHeight : new GridLength(0);
        }
    }
}