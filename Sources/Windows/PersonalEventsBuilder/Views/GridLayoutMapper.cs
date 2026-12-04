namespace PersonalEventsBuilder.Views {
    internal static class GridLayoutMapper {
        internal static UDK.WinUI.Grid.GridArea MapBounds(WinRt.GridArea nt_gridArea) {
            return new UDK.WinUI.Grid.GridArea(nt_gridArea.Column, nt_gridArea.Row, nt_gridArea.Width, nt_gridArea.Height);
        }

        internal static UDK.WinUI.Grid.ColumnExtent? MapColumnExtent(WinRt.GridExtent nt_gridExtent) {
            return nt_gridExtent.CenterColumns
                ? new UDK.WinUI.Grid.ColumnExtent(nt_gridExtent.FirstColumn, nt_gridExtent.ColumnCount, nt_gridExtent.Center)
                : null;
        }
    }
}