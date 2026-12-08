namespace UDK.WinUI.Grid {
    public readonly record struct GridPresentationParams(bool ShowBackgroundGridLines) {
        public GridPresentationParams() : this(true) {
        }
    }
}