using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableCellData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public string Text { get; }

        public HorizontalAlignment Alignment { get; }

        internal UDK.WinUI.Grid.GridArea Bounds { get; }

        public GridTableCellData(string text, UDK.WinUI.Grid.GridArea bounds, bool isHeader = false) {
            this.Text = text;
            this.Bounds = bounds;
            this.Units = bounds.Width;
            this.Alignment = isHeader ? HorizontalAlignment.Center : HorizontalAlignment.Left;
        }
    }
}