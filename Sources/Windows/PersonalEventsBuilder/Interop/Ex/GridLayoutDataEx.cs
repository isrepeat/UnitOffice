namespace PersonalEventsBuilder.Interop.Ex {
    internal static class GridLayoutDataEx {
        internal static UDK.WinUI.Grid.GridLayoutData st_ex_ToWinUI(this WinRt.IGridLayout nt_layout) {
            var nt_regions = nt_layout.Regions;
            var regions = new UDK.WinUI.Grid.GridRegionData[nt_regions.Count];
            for (int index = 0; index < regions.Length; index++) {
                var nt_region = nt_regions[index];
                var bounds = nt_region.Bounds;
                regions[index] = new UDK.WinUI.Grid.GridRegionData(
                    new UDK.WinUI.Grid.GridArea(bounds.Column, bounds.Row, bounds.Width, bounds.Height),
                    nt_region.Content
                );
            }

            var extent = nt_layout.Extent;
            return new UDK.WinUI.Grid.GridLayoutData(extent.RowCount, extent.ColumnCount, regions);
        }
    }
}