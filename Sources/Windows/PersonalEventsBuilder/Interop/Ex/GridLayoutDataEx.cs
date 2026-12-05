namespace PersonalEventsBuilder.Interop.Ex {
    internal static class GridLayoutDataEx {
        internal static UDK.WinUI.Grid.GridLayoutData st_ex_ToWinUI(this WinRt.IGridLayout nt_layout) {
            var sourceRegions = nt_layout.Regions;
            var regions = new UDK.WinUI.Grid.GridRegionData[sourceRegions.Count];
            for (int index = 0; index < regions.Length; index++) {
                var nt_region = sourceRegions[index];
                var nt_bounds = nt_region.Bounds;
                regions[index] = new UDK.WinUI.Grid.GridRegionData(
                    new UDK.WinUI.Grid.GridArea(nt_bounds.Column, nt_bounds.Row, nt_bounds.Width, nt_bounds.Height),
                    nt_region.Content,
                    nt_region.Presentation.ShowBackgroundGridLines
                );
            }

            var nt_size = nt_layout.Size;
            return new UDK.WinUI.Grid.GridLayoutData(nt_size.RowCount, nt_size.ColumnCount, regions);
        }
    }
}