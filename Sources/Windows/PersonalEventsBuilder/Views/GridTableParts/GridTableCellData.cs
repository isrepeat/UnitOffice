namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableCellData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public string Text { get; }

        public GridTableCellData(string text, int units) {
            this.Text = text;
            this.Units = units;
        }
    }
}