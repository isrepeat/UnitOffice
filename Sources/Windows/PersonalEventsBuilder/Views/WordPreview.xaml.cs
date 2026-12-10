using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class WordPreview : UserControl, UDK.IDisposibleBase {
        public string? PreviewText {
            get => (string?)this.GetValue(st_PreviewTextProperty);
            set => this.SetValue(st_PreviewTextProperty, value);
        }
        public static readonly DependencyProperty st_PreviewTextProperty = DependencyProperty.Register(
            nameof(PreviewText), typeof(string), typeof(WordPreview), new PropertyMetadata(null));

        public WordPreview() {
            this.InitializeComponent();
        }
    }
}