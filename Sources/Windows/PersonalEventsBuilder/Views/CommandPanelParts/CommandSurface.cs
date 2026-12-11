using System.Linq;
using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.CommandPanelParts {
    internal sealed class CommandSurface : UDK.WinUI.Grid.Navigation.INavigationSurface {
        public IReadOnlyList<CommandTarget> CommandTargets { get; }

        public CommandSurface(Grid buttons) {
            this.CommandTargets = buttons.Children.OfType<Controls.PlaceholderButton>().Select(placeholderButton => {
                return new CommandTarget(placeholderButton);
            }).ToArray();
        }

        //
        // UDK.WinUI.Grid.Navigation.INavigationSurface
        //
        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            return this.CommandTargets.Where(commandTarget => {
                return commandTarget.PlaceholderButton.IsEnabled && commandTarget.PlaceholderButton.Visibility == Visibility.Visible;
            });
        }

        //
        // API
        //
        public UDK.WinUI.Grid.Navigation.INavigationTarget? FindNeighbor(CommandTarget current, UDK.WinUI.Grid.Navigation.enums.NavigationDirection direction) {
            var origin = current.GetNavigationBounds();
            UDK.WinUI.Grid.Navigation.INavigationTarget? nearest = null;
            long nearestGap = long.MaxValue;
            foreach (var candidate in this.EnumerateNavigationTargets()) {
                var area = candidate.GetNavigationBounds();
                long right = (long)area.X + area.Width;
                long bottom = (long)area.Y + area.Height;
                bool onRow = area.Y <= origin.Y && origin.Y < bottom;
                bool onColumn = area.X <= origin.X && origin.X < right;
                long gap = direction switch {
                    UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Left when onRow => origin.X - right,
                    UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Right when onRow => (long)area.X - origin.X - origin.Width,
                    UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Up when onColumn => origin.Y - bottom,
                    UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Down when onColumn => (long)area.Y - origin.Y - origin.Height,
                    _ => -1,
                };
                if (gap >= 0 && gap < nearestGap) {
                    nearestGap = gap;
                    nearest = candidate;
                }
            }
            return nearest;
        }
    }
}