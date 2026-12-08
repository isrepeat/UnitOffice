namespace UDK.WinUI.Grid {
    public readonly struct GridRegion {
        public object? Data { get; }
        public GridArea Bounds { get; }
        public GridPresentationParams Presentation { get; }

        public GridRegion(GridArea bounds, object? data = null, GridPresentationParams? presentation = null) {
            this.Bounds = bounds;
            this.Data = data;
            this.Presentation = presentation ?? new GridPresentationParams();
        }
    }
}