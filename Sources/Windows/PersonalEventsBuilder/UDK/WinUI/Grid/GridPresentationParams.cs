namespace UDK.WinUI.Grid {
    public readonly struct GridPresentationParams {
        public bool ShowBackgroundGridLines { get; }

        public GridPresentationParams() : this(true) {
        }

        public GridPresentationParams(bool showBackgroundGridLines) {
            this.ShowBackgroundGridLines = showBackgroundGridLines;
        }
    }
}