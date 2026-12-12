using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class TableRowStyleSelector : StyleSelector {
        public Style Odd { get; set; } = null!;
        public Style Even { get; set; } = null!;

        protected override Style SelectStyleCore(object item, DependencyObject container) {
            var row = (GridTableRowData)item;
            return row.IsEven ? this.Even : this.Odd;
        }
    }
}