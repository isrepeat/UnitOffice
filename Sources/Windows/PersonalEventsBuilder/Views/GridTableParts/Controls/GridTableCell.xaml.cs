using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableCell : UserControl {
        public string Text {
            get => (string)this.GetValue(st_TextProperty);
            set => this.SetValue(st_TextProperty, value);
        }
        public static readonly DependencyProperty st_TextProperty = DependencyProperty.Register(
            nameof(Text),
            typeof(string),
            typeof(GridTableCell),
            new PropertyMetadata(string.Empty)
        );

        public GridTableCell() {
            this.InitializeComponent();
        }
    }
}