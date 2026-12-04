using Microsoft.UI.Xaml;

namespace UDK.WinUI.Layout {
    public sealed class Splitter : DependencyObject {
        public int CollapsePriority { get; set; }
        public Style? Style { get; set; }
        public double Thickness { get; set; } = double.NaN;
        public double HitTestSize { get; set; } = double.NaN;
    }
}