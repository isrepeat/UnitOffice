using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

using UDK.WinUI.Grid;

namespace PersonalEventsBuilder.Views {
    public sealed class FormRectangle : UserControl, IGridNavigationTarget {
        //
        // IGridNavigationTarget
        //
        public GridArea Bounds => this.DataContext is GridArea area ? area : default;

        //
        // IGridNavigationTarget
        //
        public GridAddress FocusAddress(GridAddress address) => new(this.Bounds.Column, this.Bounds.Row);

        public GridArea FocusArea(GridAddress address) => this.Bounds;

        public FrameworkElement FocusElement(GridAddress address) => this;

        public void SetActiveAddress(GridAddress? address) {
            if (address.HasValue) {
                this.Focus(FocusState.Programmatic);
            }
        }
    }
}