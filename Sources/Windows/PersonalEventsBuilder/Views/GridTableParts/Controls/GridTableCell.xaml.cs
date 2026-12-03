using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableCell : UserControl, UDK.WinUI.Grid.IGridNavigationTarget {
        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea Bounds => ((CellValue)this.DataContext).Bounds;

        public GridTableCell() {
            this.InitializeComponent();
        }

        //
        // IGridNavigationTarget
        //
        public UDK.WinUI.Grid.GridArea FocusArea(UDK.WinUI.Grid.GridAddress gridAddress) => this.Bounds;
        public UDK.WinUI.Grid.GridAddress FocusAddress(UDK.WinUI.Grid.GridAddress gridAddress) => gridAddress;
        public FrameworkElement FocusElement(UDK.WinUI.Grid.GridAddress gridAddress) => this;

        public void SetActiveAddress(UDK.WinUI.Grid.GridAddress? gridAddress) {
        }
    }
}