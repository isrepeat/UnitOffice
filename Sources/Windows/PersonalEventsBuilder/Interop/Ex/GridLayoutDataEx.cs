namespace PersonalEventsBuilder.Interop.Ex {
    internal static class GridLayoutDataEx {
        internal static UDK.WinUI.Grid.GridRegionData? ex_FindField(this UDK.WinUI.Grid.GridLayoutData layout, WinRt.enums.FormFieldId nt_id, int occurrence = 0) {
            System.ArgumentOutOfRangeException.ThrowIfNegative(occurrence);
            foreach (var region in layout.Regions) {
                if (region.Content is WinRt.enums.FormFieldId nt_field && nt_field == nt_id) {
                    if (occurrence == 0) {
                        return region;
                    }
                    --occurrence;
                }
            }
            return null;
        }

        internal static UDK.WinUI.Grid.GridLayoutData ex_ToWinUI(this WinRt.IGridLayout nt_layout) {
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