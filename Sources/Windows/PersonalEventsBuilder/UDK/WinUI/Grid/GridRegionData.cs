namespace UDK.WinUI.Grid {
    public readonly struct GridRegionData {
        public object? Content { get; }
        public GridArea Bounds { get; }

        public GridRegionData(GridArea bounds, object? content = null) {
            this.Bounds = bounds;
            this.Content = content;
        }
    }
}