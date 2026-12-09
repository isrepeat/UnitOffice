using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableCellData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public string Text { get; }

        public HorizontalAlignment Alignment { get; }

        public GridTableCellData(string text, int units, bool isHeader = false) {
            this.Text = text;
            this.Units = units;
            this.Alignment = isHeader ? HorizontalAlignment.Center : HorizontalAlignment.Left;
        }
    }
}