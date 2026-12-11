using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Controls {
    public sealed partial class PlaceholderButton : Button, UDK.IDisposableBase {
        public string PlaceholderLines_LineWidths {
            get => (string)this.GetValue(st_PlaceholderLines_LineWidthsProperty);
            set => this.SetValue(st_PlaceholderLines_LineWidthsProperty, value);
        }
        public static readonly DependencyProperty st_PlaceholderLines_LineWidthsProperty = DependencyProperty.Register(
            nameof(PlaceholderLines_LineWidths), typeof(string), typeof(PlaceholderButton), new PropertyMetadata("33"));

        public PlaceholderButton() {
            this.InitializeComponent();
            this.Click += (_, _) => this.Focus(FocusState.Programmatic);
        }

    }
}