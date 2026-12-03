namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class TableRegionData {
        public WinRt.ITable Table { get; }
        public UDK.WinUI.Grid.GridArea Bounds { get; }

        internal TableRegionData(WinRt.ITable nt_table, UDK.WinUI.Grid.GridArea gridArea) {
            this.Table = nt_table;
            this.Bounds = gridArea;
        }
    }
}