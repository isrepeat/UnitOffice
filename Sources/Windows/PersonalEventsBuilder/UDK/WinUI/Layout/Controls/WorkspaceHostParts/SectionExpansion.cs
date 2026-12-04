using System;
using System.Diagnostics;
using Windows.Foundation;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class SectionExpansion {
        private bool shown;
        private bool firstFrame;
        private bool measureOnLoad;
        private double to;
        private double from;
        private Action? reveal;
        private GridLength expandedHeight;
        private readonly Zone zone;
        private readonly Border frame;
        private readonly Border content;
        private readonly Action updateSeparators;
        private readonly Stopwatch animation = new();
        private readonly RowDefinition row;

        internal SectionExpansion(Zone zone, Border frame, RowDefinition row, Action updateSeparators) {
            this.zone = zone;
            this.frame = frame;
            this.content = (Border)frame.Child;
            ((SectionContent)this.content.Child).Settled += this.RevealWhenReady;
            var visual = Microsoft.UI.Xaml.Hosting.ElementCompositionPreview.GetElementVisual(frame);
            visual.Clip = visual.Compositor.CreateInsetClip();
            this.row = row;
            this.updateSeparators = updateSeparators;
            this.expandedHeight = row.Height;
            this.shown = zone.IsShown;
            zone.RegisterPropertyChangedCallback(Zone.st_IsAvailableProperty, (_, _) => this.Start());
            zone.RegisterPropertyChangedCallback(Zone.st_IsExpandedProperty, (_, _) => this.Start());
            frame.Unloaded += (_, _) => {
                if (this.animation.IsRunning) {
                    this.Finish();
                }
            };
            if (!this.shown) {
                this.Finish();
                updateSeparators();
            }
        }

        internal void Reveal(Action scrollToSection) {
            if (!this.zone.IsAvailable) {
                return;
            }
            if (this.shown && !this.animation.IsRunning) {
                scrollToSection();
                return;
            }
            this.reveal = scrollToSection;
            this.zone.IsExpanded = true;
        }

        private void Start() {
            if (this.shown == this.zone.IsShown) {
                return;
            }
            this.shown = this.zone.IsShown;
            if (!this.shown && !this.animation.IsRunning) {
                this.expandedHeight = this.row.Height;
            }
            this.from = this.frame.Visibility == Visibility.Collapsed ? 0 : this.row.ActualHeight;
            this.frame.Visibility = Visibility.Visible;
            this.frame.Child = this.content;
            this.row.MinHeight = 0;
            this.to = 0;
            this.measureOnLoad = this.shown && !this.expandedHeight.IsAbsolute;
            if (this.shown && this.expandedHeight.IsAbsolute) {
                this.to = Math.Clamp(this.expandedHeight.Value, this.zone.MinSize, this.zone.MaxSize);
            }
            this.updateSeparators();
            if (!this.frame.IsLoaded || !new UISettings().AnimationsEnabled) {
                this.Finish();
                return;
            }
            // Открытую Auto-строку и её дальнейшую подгонку ведёт один измеритель.
            if (this.shown && this.expandedHeight.IsAuto) {
                CompositionTarget.Rendering -= this.OnFrame;
                this.animation.Reset();
                this.content.Height = double.NaN;
                this.content.VerticalAlignment = VerticalAlignment.Stretch;
                this.row.MinHeight = this.zone.MinSize;
                this.row.Height = GridLength.Auto;
                ((SectionContent)this.content.Child).OpenFrom(this.from);
                return;
            }
            if (!this.animation.IsRunning) {
                CompositionTarget.Rendering += this.OnFrame;
            }
            // Строка меняет высоту, а таблица сохраняет размер и обрезается по границе строки.
            this.content.VerticalAlignment = VerticalAlignment.Top;
            if (this.shown) {
                this.content.Height = this.measureOnLoad ? double.NaN : this.to;
            } else if (double.IsNaN(this.content.Height)) {
                this.content.Height = this.from;
            }
            this.row.Height = new GridLength(this.from);
            this.firstFrame = true;
            this.animation.Restart();
        }

        private void OnFrame(object? sender, object args) {
            // После возврата в дерево дочерние сетки подключают оси в Loaded.
            // Измеряем полную высоту перед первым шагом анимации.
            if (this.measureOnLoad) {
                if (!this.content.IsLoaded) {
                    return;
                }
                this.content.Measure(new Size(((FrameworkElement)this.frame.Parent).ActualWidth, double.PositiveInfinity));
                this.to = Math.Clamp(this.content.DesiredSize.Height, this.zone.MinSize, this.zone.MaxSize);
                this.content.Height = this.to;
                this.measureOnLoad = false;
                this.animation.Restart();
            }
            if (this.firstFrame) {
                this.firstFrame = false;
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
            this.frame.Visibility = this.shown ? Visibility.Visible : Visibility.Collapsed;
            this.frame.Child = this.shown ? this.content : null;
            this.content.Height = double.NaN;
            this.content.VerticalAlignment = VerticalAlignment.Stretch;
            this.row.MinHeight = this.shown ? this.zone.MinSize : 0;
            this.row.Height = this.shown ? this.expandedHeight : new GridLength(0);
            this.RevealWhenReady();
        }

        private void RevealWhenReady() {
            var scrollToSection = this.reveal;
            this.reveal = null;
            if (this.shown && scrollToSection is not null) {
                this.frame.UpdateLayout();
                scrollToSection();
            }
        }
    }
}