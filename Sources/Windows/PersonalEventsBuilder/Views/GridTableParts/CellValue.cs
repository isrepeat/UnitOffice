namespace PersonalEventsBuilder.Views.GridTableParts {
    public readonly struct CellValue {
        public string Text { get; }
        public UDK.WinUI.Grid.GridArea Bounds { get; }

        public CellValue(UDK.WinUI.Grid.GridArea gridArea, string text) {
            this.Bounds = gridArea;
            this.Text = text;
        }
    }
}