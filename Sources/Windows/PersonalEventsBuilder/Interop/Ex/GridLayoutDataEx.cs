using System.Collections.Generic;

namespace PersonalEventsBuilder.Interop.Ex {
    internal static class GridLayoutDataEx {
        internal static IEnumerable<UDK.WinUI.Grid.GridRegionData> ex_GetRegionsInGroup(
            this UDK.WinUI.Grid.GridLayoutData gridLayoutData,
            WinRt.FormGroupKey formGroupKey
        ) {
            foreach (UDK.WinUI.Grid.GridRegionData gridRegionData in gridLayoutData.Regions) {
                if (gridRegionData.Key is WinRt.FormFieldKey formFieldKey && formFieldKey.FormGroupKey.Equals(formGroupKey)) {
                    yield return gridRegionData;
                }
            }
        }

        internal static UDK.WinUI.Grid.GridLayoutData ex_ToWinUI(this WinRt.IGridLayoutData nt_layout) {
            var sourceRegions = nt_layout.Regions;
            var regions = new UDK.WinUI.Grid.GridRegionData[sourceRegions.Count];
            for (int index = 0; index < regions.Length; index++) {
                var nt_region = sourceRegions[index];
                regions[index] = new UDK.WinUI.Grid.GridRegionData(
                    nt_region.Bounds.ex_ToWinUI(),
                    nt_region.Content,
                    nt_region.Presentation.ShowBackgroundGridLines,
                    nt_region.Key
                );
            }
            return new UDK.WinUI.Grid.GridLayoutData(nt_layout.GridBounds.ex_ToWinUI(), nt_layout.ContentBounds.ex_ToWinUI(), regions);
        }

        private static UDK.WinUI.Grid.GridArea ex_ToWinUI(this WinRt.GridArea area) {
            return new UDK.WinUI.Grid.GridArea(area.X, area.Y, area.Width, area.Height);
        }
    }
}