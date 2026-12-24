namespace UDK.WinUI.Grid {
    public readonly struct GridPresentationParams {
        public bool IsEnabled { get; }
        public bool ShowBackgroundGridLines { get; }

        public GridPresentationParams() : this(true) {
        }

        public GridPresentationParams(bool showBackgroundGridLines, bool isEnabled = true) {
            this.IsEnabled = isEnabled;
            this.ShowBackgroundGridLines = showBackgroundGridLines;
        }
    }
}