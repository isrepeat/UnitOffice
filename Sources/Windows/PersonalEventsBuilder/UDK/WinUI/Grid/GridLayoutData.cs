using System.Collections.Generic;

namespace UDK.WinUI.Grid {
    public sealed class GridLayoutData {
        public GridArea GridBounds { get; }
        public GridArea ContentBounds { get; }
        public IReadOnlyList<GridRegionData> Regions { get; }

        public GridRegionData? FindRegion(object key) {
            System.ArgumentNullException.ThrowIfNull(key);
            foreach (GridRegionData gridRegionData in this.Regions) {
                if (object.Equals(gridRegionData.Key, key)) {
                    return gridRegionData;
                }
            }
            return null;
        }

        public GridLayoutData(GridArea gridBounds, GridArea contentBounds, IReadOnlyList<GridRegionData> regions) {
            this.GridBounds = gridBounds;
            this.ContentBounds = contentBounds;
            this.Regions = regions;
        }
    }
}