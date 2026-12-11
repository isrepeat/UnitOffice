using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableCell : UserControl, UDK.WinUI.Grid.Navigation.INavigationTarget, UDK.IDisposibleBase {
        //
        // INavigationTarget
        //
        FrameworkElement UDK.WinUI.Grid.Navigation.INavigationTarget.FocusElement => this;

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

        internal UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        public GridTableCell() {
            this.InitializeComponent();
        }

        //
        // INavigationTarget
        //
        public UDK.WinUI.Grid.GridArea GetNavigationBounds() {
            return this.NavigationBounds;
        }

        public bool TryActivate() {
            return this.Focus(FocusState.Keyboard);
        }

        public void Deactivate() {
        }
    }
}