using System.Collections.Generic;

namespace UDK.WinUI.Grid {
    public sealed class GridLayoutData {
        public GridArea GridBounds { get; }
        public GridArea ContentBounds { get; }
        public IReadOnlyList<GridRegionData> Regions { get; }

        public GridLayoutData(GridArea gridBounds, GridArea contentBounds, IReadOnlyList<GridRegionData> regions) {
            this.GridBounds = gridBounds;
            this.ContentBounds = contentBounds;
            this.Regions = regions;
        }
    }
}