namespace UDK.WinUI.Grid {
    public readonly struct GridArea : System.IEquatable<GridArea> {
        public int X { get; }
        public int Y { get; }
        public int Width { get; }
        public int Height { get; }

        public GridArea(int x, int y, int width, int height) {
            this.X = x;
            this.Y = y;
            this.Width = width;
            this.Height = height;
        }

        public bool Equals(GridArea other) => this.X == other.X && this.Y == other.Y && this.Width == other.Width && this.Height == other.Height;
        public override bool Equals(object? obj) => obj is GridArea other && this.Equals(other);
        public override int GetHashCode() => System.HashCode.Combine(this.X, this.Y, this.Width, this.Height);

        public static bool operator ==(GridArea left, GridArea right) => left.Equals(right);
        public static bool operator !=(GridArea left, GridArea right) => !left.Equals(right);

        public bool IsEmpty => this.Width <= 0 || this.Height <= 0;
    }
}