using System;
using System.Linq;
using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

using XamlGrid = Microsoft.UI.Xaml.Controls.Grid;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class SectionHeaders {
        private readonly bool customHorizontalScroll;
        private readonly XamlGrid grid;
        private readonly StackPanel headers;
        private readonly ScrollViewer viewer;
        private readonly List<(Zone Zone, int Track)> sections;

        internal SectionHeaders(XamlGrid grid, ScrollViewer viewer, StackPanel headers, List<(Zone Zone, int Track)> sections, bool customHorizontalScroll) {
            this.grid = grid;
            this.viewer = viewer;
            this.headers = headers;
            this.sections = sections;
            this.customHorizontalScroll = customHorizontalScroll;
            viewer.ViewChanged += this.OnViewChanged;
            grid.LayoutUpdated += this.OnLayoutUpdated;
            grid.BringIntoViewRequested += this.OnBringIntoView;
        }

        internal void Add(Button button) {
            button.Click += this.OnHeaderClick;
            this.headers.Children.Add(button);
        }

        internal void AddTab(StackPanel panel, XamlGrid tab, Zone zone, Action reveal) {
            var toggle = (Button)tab.FindName("Toggle");
            var close = (Button)tab.FindName("Close");
            var label = (Button)tab.FindName("Label");
            var highlight = (Border)tab.FindName("RowHighlight");
            tab.PointerEntered += (_, _) => highlight.Opacity = 1;
            tab.PointerExited += (_, _) => highlight.Opacity = 0;
            label.Content = zone.Title;
            if (!zone.CanClose) {
                XamlGrid.SetColumnSpan(label, zone.CanCollapse ? 2 : 3);
            }
            label.Click += (_, _) => reveal();
            close.Visibility = zone.CanClose ? Visibility.Visible : Visibility.Collapsed;
            close.Click += (_, _) => zone.IsAvailable = false;
            toggle.Visibility = zone.CanCollapse ? Visibility.Visible : Visibility.Collapsed;
            toggle.Click += (_, _) => zone.IsExpanded = !zone.IsExpanded;
            Microsoft.UI.Xaml.Automation.AutomationProperties.SetName(toggle, zone.Title);
            void UpdateTab() {
                tab.Visibility = zone.IsAvailable ? Visibility.Visible : Visibility.Collapsed;
                label.Opacity = zone.IsExpanded || !zone.CanCollapse ? 1 : 0.55;
                ((FontIcon)toggle.Content).Glyph = zone.IsExpanded ? "\uE70D" : "\uE76C";
            }
            zone.RegisterPropertyChangedCallback(Zone.IsAvailableProperty, (_, _) => UpdateTab());
            zone.RegisterPropertyChangedCallback(Zone.IsExpandedProperty, (_, _) => UpdateTab());
            UpdateTab();
            panel.Children.Add(tab);
        }

        internal void ScrollTo(int track) => this.viewer.ChangeView(null, this.TopOf(track), null, true);

        private void OnHeaderClick(object sender, RoutedEventArgs args) {
            int index = this.headers.Children.IndexOf((Button)sender);
            double covered = this.headers.Children.Take(index).Cast<Button>().Sum(header => header.ActualHeight);
            this.viewer.ChangeView(null, Math.Max(0, this.TopOf(this.sections[index].Track) - covered), null, true);
        }

        private double TopOf(int track) => this.grid.RowDefinitions.Take(track).Sum(row => row.ActualHeight);

        private void OnViewChanged(object? sender, ScrollViewerViewChangedEventArgs args) => this.UpdateHeaders();

        private void OnLayoutUpdated(object? sender, object args) => this.UpdateHeaders();

        private void UpdateHeaders() {
            double covered = 0;
            for (int i = 0; i < this.headers.Children.Count; i++) {
                var row = this.grid.RowDefinitions[this.sections[i].Track];
                var visibility = this.sections[i].Zone.IsShown && row.ActualHeight > 0 && this.TopOf(this.sections[i].Track) + row.ActualHeight <= this.viewer.VerticalOffset + covered
                    ? Visibility.Visible : Visibility.Collapsed;
                if (this.headers.Children[i].Visibility != visibility) {
                    this.headers.Children[i].Visibility = visibility;
                }
                if (visibility == Visibility.Visible) {
                    covered += ((Button)this.headers.Children[i]).ActualHeight;
                }
            }
        }

        private void OnBringIntoView(UIElement sender, BringIntoViewRequestedEventArgs args) {
            if (!args.AnimationDesired || !this.customHorizontalScroll && this.viewer.ScrollableWidth > 0) {
                return;
            }
            var bounds = args.TargetElement.TransformToVisual(this.grid).TransformBounds(args.TargetRect);
            double offset = this.viewer.VerticalOffset;
            double covered = this.headers.ActualHeight;
            if (bounds.Top < offset + covered || bounds.Height > this.viewer.ViewportHeight - covered) {
                offset = bounds.Top - covered;
            } else if (bounds.Bottom > offset + this.viewer.ViewportHeight) {
                offset = bounds.Bottom - this.viewer.ViewportHeight;
            }
            args.Handled = true;
            if (offset != this.viewer.VerticalOffset) {
                this.viewer.ChangeView(null, Math.Clamp(offset, 0, this.viewer.ScrollableHeight), null, false);
            }
        }
    }
}