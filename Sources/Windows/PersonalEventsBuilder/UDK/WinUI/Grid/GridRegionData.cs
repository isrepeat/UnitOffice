namespace UDK.WinUI.Grid {
    public readonly struct GridRegionData {
        public object? Key { get; }
        public object? Data { get; }
        public GridArea Bounds { get; }
        public bool ShowBackgroundGridLines { get; }

        public GridRegionData(GridArea bounds, object? data = null, bool showBackgroundGridLines = true, object? key = null) {
            this.Key = key;
            this.Bounds = bounds;
            this.Data = data;
            this.ShowBackgroundGridLines = showBackgroundGridLines;
        }
    }
}