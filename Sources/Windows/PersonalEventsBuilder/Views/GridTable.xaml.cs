using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl {
        public UDK.WinUI.Grid.GridAxesDesc? GridAxesDesc {
            get => (UDK.WinUI.Grid.GridAxesDesc?)this.GetValue(GridAxesDescProperty);
            set => this.SetValue(GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc),
            typeof(UDK.WinUI.Grid.GridAxesDesc),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(GridLayoutDataProperty);
            set => this.SetValue(GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public GridTable() {
            this.InitializeComponent();
        }
    }
}