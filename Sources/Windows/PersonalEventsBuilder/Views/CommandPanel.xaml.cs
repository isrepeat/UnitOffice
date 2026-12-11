using System;
using System.Linq;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class CommandPanel :
        UserControl,
        UDK.WinUI.Navigation.IKeyboardNavigationArea,
        UDK.IDisposableBase {
        //
        // IKeyboardNavigationArea
        //
        FrameworkElement? UDK.WinUI.Navigation.IKeyboardNavigationArea.CurrentFocusElement => this.navigator.CurrentFocusElement;
        event EventHandler? UDK.WinUI.Navigation.IKeyboardNavigationArea.CurrentFocusElementChanged {
            add {
                this.navigator.CurrentFocusElementChanged += value;
            }
            remove {
                this.navigator.CurrentFocusElementChanged -= value;
            }
        }

        private readonly CommandPanelParts.CommandSurface commandSurface;
        private readonly UDK.WinUI.Grid.Navigation.Navigator navigator;

        public CommandPanel() {
            this.InitializeComponent();
            this.commandSurface = new CommandPanelParts.CommandSurface(this.Buttons);
            this.navigator = new UDK.WinUI.Grid.Navigation.Navigator(this.commandSurface);
        }

        //
        // UDK.WinUI.Navigation.IKeyboardNavigationArea
        //
        bool UDK.WinUI.Navigation.IKeyboardNavigationArea.FocusArea() {
            this.navigator.TrackFocus(null);
            return this.navigator.FocusArea();
        }

        bool UDK.WinUI.Navigation.IKeyboardNavigationArea.Move(UDK.WinUI.Grid.Navigation.enums.NavigationDirection navigationDirection) {
            if (this.navigator.Current is not CommandPanelParts.CommandTarget current) {
                return this.navigator.FocusArea();
            }
            var next = this.commandSurface.FindNeighbor(current, navigationDirection);
            return next != null && this.navigator.TryActivate(next);
        }

        //
        // Internal
        //
        internal void FocusMode(string mode) {
            this.Buttons.Children
                .OfType<Controls.PlaceholderButton>()
                .FirstOrDefault(placeholderButton => {
                    return Equals(placeholderButton.CommandParameter, mode);
                })
                ?.Focus(FocusState.Programmatic);
        }

        private void OnCommandGotFocus(object sender, RoutedEventArgs args) {
            this.navigator.TrackFocus(this.commandSurface.CommandTargets.FirstOrDefault(commandTarget => {
                return ReferenceEquals(commandTarget.PlaceholderButton, args.OriginalSource);
            }));
        }
    }
}