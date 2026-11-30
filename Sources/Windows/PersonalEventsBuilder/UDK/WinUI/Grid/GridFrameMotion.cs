using System;

namespace UDK.WinUI.Grid {
    internal static class GridFrameMotion {
        internal static double Remaining(TimeSpan elapsed) =>
            Math.Pow(Math.Max(0, 1 - elapsed.TotalMilliseconds / 150), 3);
    }
}