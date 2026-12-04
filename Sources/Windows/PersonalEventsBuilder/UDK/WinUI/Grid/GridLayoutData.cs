using System.Collections.Generic;

namespace UDK.WinUI.Grid {
    public sealed class GridLayoutData {
        public int RowCount { get; }
        public int ColumnCount { get; }
        public IReadOnlyList<GridRegionData> Regions { get; }

        public GridLayoutData(int rowCount, int columnCount, IReadOnlyList<GridRegionData> regions) {
            this.RowCount = rowCount;
            this.ColumnCount = columnCount;
            this.Regions = regions;
        }
    }
}