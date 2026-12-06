namespace UDK.WinUI.Grid {
    public readonly struct ColumnRange {
        public int Count { get; }
        public int CenterWidth { get; }
        public int CenterColumn { get; }

        public ColumnRange(int count, int centerColumn, int centerWidth) {
            this.Count = count;
            this.CenterColumn = centerColumn;
            this.CenterWidth = centerWidth;
        }
    }
}