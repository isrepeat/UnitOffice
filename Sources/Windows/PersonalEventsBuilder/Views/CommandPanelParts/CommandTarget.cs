using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.CommandPanelParts {
    internal sealed class CommandTarget : UDK.WinUI.Grid.Navigation.INavigationTarget {
        //
        // INavigationTarget
        //
        FrameworkElement UDK.WinUI.Grid.Navigation.INavigationTarget.FocusElement => this.PlaceholderButton;

        public Controls.PlaceholderButton PlaceholderButton { get; }

        public CommandTarget(Controls.PlaceholderButton placeholderButton) {
            this.PlaceholderButton = placeholderButton;
        }

        //
        // UDK.WinUI.Grid.Navigation.INavigationTarget
        //
        public UDK.WinUI.Grid.GridArea GetNavigationBounds() {
            return new UDK.WinUI.Grid.GridArea(
                Grid.GetColumn(this.PlaceholderButton),
                Grid.GetRow(this.PlaceholderButton),
                Grid.GetColumnSpan(this.PlaceholderButton),
                Grid.GetRowSpan(this.PlaceholderButton)
            );
        }

        public bool TryActivate() {
            if (!this.PlaceholderButton.Focus(FocusState.Keyboard)) {
                return false;
            }
            this.PlaceholderButton.StartBringIntoView();
            return true;
        }

        public void Deactivate() {
        }
    }
}