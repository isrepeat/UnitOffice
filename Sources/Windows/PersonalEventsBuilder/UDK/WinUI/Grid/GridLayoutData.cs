using System.Collections.Generic;

namespace UDK.WinUI.Grid {
    public sealed class GridLayoutData {
        public GridArea Bounds { get; }
        public int RowCount => this.Bounds.Height;
        public int ColumnCount => this.Bounds.Width;
        public IReadOnlyList<GridRegionData> Regions { get; }

        public GridLayoutData(int rowCount, int columnCount, IReadOnlyList<GridRegionData> regions)
            : this(new GridArea(0, 0, columnCount, rowCount), regions) {
        }

        public GridLayoutData(GridArea bounds, IReadOnlyList<GridRegionData> regions) {
            this.Bounds = bounds;
            this.Regions = regions;
        }
    }
}