namespace UDK.WinUI.Grid {
    public readonly struct GridRegionData {
        public object? Key { get; }
        public object? Content { get; }
        public GridArea Bounds { get; }
        public bool ShowBackgroundGridLines { get; }

        public GridRegionData(GridArea bounds, object? content = null, bool showBackgroundGridLines = true, object? key = null) {
            this.Key = key;
            this.Bounds = bounds;
            this.Content = content;
            this.ShowBackgroundGridLines = showBackgroundGridLines;
        }
    }
}