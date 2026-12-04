using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class EventForm : UserControl {
        public UDK.WinUI.Grid.GridLayout? GridLayout {
            get => (UDK.WinUI.Grid.GridLayout?)this.GetValue(GridLayoutProperty);
            set => this.SetValue(GridLayoutProperty, value);
        }
        public static readonly DependencyProperty GridLayoutProperty = DependencyProperty.Register(
            nameof(GridLayout),
            typeof(UDK.WinUI.Grid.GridLayout),
            typeof(EventForm),
            new PropertyMetadata(null)
        );

        public UDK.WinUI.Grid.GridLayoutData FormLayoutData { get; } = new UDK.WinUI.Grid.GridLayoutData(
            rowCount: 3,
            columnCount: 6,
            regions: new UDK.WinUI.Grid.GridRegionData[] {
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(0, 0, 2, 1)),
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(3, 0, 1, 2)),
                new UDK.WinUI.Grid.GridRegionData(new UDK.WinUI.Grid.GridArea(1, 2, 3, 1)),
            }
        );

        public EventForm() {
            this.InitializeComponent();
        }
    }
}