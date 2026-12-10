using System.Linq;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class CommandPanel : UserControl, UDK.IDisposibleBase {
        public CommandPanel() {
            this.InitializeComponent();
        }

        internal void FocusMode(string mode) {
            this.Buttons.Children
                .OfType<Controls.PlaceholderButton>()
                .FirstOrDefault(button => Equals(button.CommandParameter, mode))
                ?.Focus(FocusState.Programmatic);
        }
    }
}