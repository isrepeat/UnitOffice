using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class EventForm : UserControl {
        public UDK.WinUI.Grid.GridAxesDesc? GridAxesDesc {
            get => (UDK.WinUI.Grid.GridAxesDesc?)this.GetValue(GridAxesDescProperty);
            set => this.SetValue(GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc),
            typeof(UDK.WinUI.Grid.GridAxesDesc),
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