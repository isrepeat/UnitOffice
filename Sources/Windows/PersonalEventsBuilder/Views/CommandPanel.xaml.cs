using System.Linq;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class CommandPanel : UserControl, UDK.WinUI.Navigation.IKeyboardNavigationArea {
        public CommandPanel() {
            this.InitializeComponent();
        }

        //
        // IKeyboardNavigationArea
        //
        public bool FocusArea() => this.Buttons.FocusArea();

        internal void FocusMode(string mode) {
            this.Buttons.Children
                .OfType<Controls.PlaceholderButton>()
                .FirstOrDefault(button => Equals(button.CommandParameter, mode))
                ?.Focus(FocusState.Programmatic);
        }

        public void MoveFocus(VirtualKey direction) => this.Buttons.MoveFocus(direction);
    }
}