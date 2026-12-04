using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl {
        public UDK.WinUI.Grid.GridAxesDesc? GridAxesDesc {
            get => (UDK.WinUI.Grid.GridAxesDesc?)this.GetValue(st_GridAxesDescProperty);
            set => this.SetValue(st_GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty st_GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc),
            typeof(UDK.WinUI.Grid.GridAxesDesc),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(st_GridLayoutDataProperty);
            set => this.SetValue(st_GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty st_GridLayoutDataProperty = DependencyProperty.Register(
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