using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class TableRowStyleSelector : StyleSelector {
        public Style Header { get; set; } = null!;
        public Style Odd { get; set; } = null!;
        public Style Even { get; set; } = null!;

        protected override Style SelectStyleCore(object item, DependencyObject container) {
            var row = (GridTableRowData)item;
            if (row.IsHeader) {
                return this.Header;
            }
            return row.IsEven ? this.Even : this.Odd;
        }
    }
}