using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableCell :
        UserControl,
        UDK.WinUI.Grid.Navigation.INavigationTarget,
        UDK.IDisposableBase {
        //
        // INavigationTarget
        //
        FrameworkElement UDK.WinUI.Grid.Navigation.INavigationTarget.FocusElement => this;

        public string Text {
            get => (string)this.GetValue(TextProperty);
            set => this.SetValue(TextProperty, value);
        }
        public static readonly DependencyProperty TextProperty = DependencyProperty.Register(
            nameof(Text),
            typeof(string),
            typeof(GridTableCell),
            new PropertyMetadata(string.Empty)
        );

        internal UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        internal event EventHandler? Activated;
        internal event EventHandler? Deactivated;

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
            // При быстром переходе разметка уже готова, а событие Loaded ещё в очереди.
            if (this.XamlRoot == null || !this.IsEnabled || this.DataContext is not GridTableCellData) {
                return false;
            }
            this.Activated?.Invoke(this, EventArgs.Empty);
            return true;
        }

        public void Deactivate() {
            this.Deactivated?.Invoke(this, EventArgs.Empty);
        }
    }
}