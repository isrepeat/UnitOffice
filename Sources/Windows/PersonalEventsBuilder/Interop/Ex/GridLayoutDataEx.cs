using System.Collections.Generic;

namespace PersonalEventsBuilder.Interop.Ex {
    internal static class GridLayoutDataEx {
        internal static IEnumerable<UDK.WinUI.Grid.GridRegion> ex_GetRegionsInGroup(
            this UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> gridLayoutData,
            WinRt.GroupKey groupKey
        ) {
            for (int index = 0; index < gridLayoutData.Regions.Count; index++) {
                if (gridLayoutData.GetRegionKey(index) is WinRt.RegionKey regionKey && regionKey.Group.Equals(groupKey)) {
                    yield return gridLayoutData.Regions[index];
                }
            }
        }

        internal static UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey> ex_ToWinUI(
            this WinRt.IGridLayoutData nt_layout,
            UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey>? prefix = null
        ) {
            var sourceRegions = nt_layout.Regions;
            var regions = new UDK.WinUI.Grid.GridRegion[sourceRegions.Count];
            var keys = new WinRt.RegionKey?[regions.Length];
            int index = 0;
            if (prefix != null) {
                for (; index < prefix.Regions.Count; index++) {
                    regions[index] = prefix.Regions[index];
                    keys[index] = prefix.GetRegionKey(index);
                }
            }
            for (; index < regions.Length; index++) {
                keys[index] = nt_layout.GetRegionKey((uint)index);
                var nt_region = sourceRegions[index];
                regions[index] = new UDK.WinUI.Grid.GridRegion(
                    nt_region.Bounds.ex_ToWinUI(),
                    nt_region.Data,
                    new UDK.WinUI.Grid.GridPresentationParams(nt_region.Presentation.ShowBackgroundGridLines)
                );
            }
            return new UDK.WinUI.Grid.GridLayoutData<WinRt.RegionKey>(
                nt_layout.GridBounds.ex_ToWinUI(),
                nt_layout.ContentBounds.ex_ToWinUI(),
                regions,
                keys,
                FindChild
            );
        }

        private static object? FindChild(object data, object key) {
            while (data is WinRt.IGridRegion region) {
                data = region.Data;
            }
            return (data as WinRt.ILookupScope)?.Find(key);
        }

        private static UDK.WinUI.Grid.GridArea ex_ToWinUI(this WinRt.GridArea area) {
            return new UDK.WinUI.Grid.GridArea(area.X, area.Y, area.Width, area.Height);
        }
    }
}