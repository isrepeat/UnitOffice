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

        internal static UDK.WinUI.Grid.GridLayoutData ex_ToWinUI(this WinRt.IGridLayoutData nt_layout) {
            var sourceRegions = nt_layout.Regions;
            var regions = new UDK.WinUI.Grid.GridRegionData[sourceRegions.Count];
            for (int index = 0; index < regions.Length; index++) {
                var nt_region = sourceRegions[index];
                regions[index] = new UDK.WinUI.Grid.GridRegionData(
                    nt_region.Bounds.ex_ToWinUI(),
                    nt_region.Content,
                    nt_region.Presentation.ShowBackgroundGridLines
                );
            }
            return new UDK.WinUI.Grid.GridLayoutData(nt_layout.GridBounds.ex_ToWinUI(), nt_layout.ContentBounds.ex_ToWinUI(), regions);
        }

        private static UDK.WinUI.Grid.GridArea ex_ToWinUI(this WinRt.GridArea area) {
            return new UDK.WinUI.Grid.GridArea(area.X, area.Y, area.Width, area.Height);
        }
    }
}