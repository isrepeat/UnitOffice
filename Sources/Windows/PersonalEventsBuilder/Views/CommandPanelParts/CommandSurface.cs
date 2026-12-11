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
    }
}