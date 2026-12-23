namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableColumn : UDK.WinUI.Layout.IWeightedTrack {
        public int? Offset => this.X;
        public int Units { get; }
        public string Title { get; }

        internal int X { get; }

        internal GridTableColumn(int x, int units, string title) {
            this.X = x;
            this.Units = units;
            this.Title = title;
        }
    }
}