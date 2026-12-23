namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableCellData : UDK.WinUI.Layout.IWeightedTrack {
        //
        // UDK.WinUI.Layout.IWeightedTrack
        //
        public int? Offset => this.Bounds.X;
        public int Units { get; }

        public string Text { get; }

        internal UDK.WinUI.Grid.GridArea Bounds { get; }

        internal GridTableRowData Row { get; }

        internal GridTableCellData(GridTableRowData row, string text, UDK.WinUI.Grid.GridArea bounds) {
            this.Row = row;
            this.Text = text;
            this.Bounds = bounds;
            this.Units = bounds.Width;
        }
    }
}