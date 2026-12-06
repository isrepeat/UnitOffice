namespace UDK.WinUI.Grid {
    public readonly struct ColumnRange {
        public int FirstColumn { get; }
        public int Count { get; }
        public int CenterWidth { get; }
        public int CenterColumn { get; }

        public ColumnRange(int count, int centerColumn, int centerWidth, int firstColumn = 0) {
            this.FirstColumn = firstColumn;
            this.Count = count;
            this.CenterColumn = centerColumn;
            this.CenterWidth = centerWidth;
        }
    }
}