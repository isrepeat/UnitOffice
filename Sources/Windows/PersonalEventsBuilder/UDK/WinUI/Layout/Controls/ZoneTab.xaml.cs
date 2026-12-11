using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;

namespace UDK.WinUI.Layout.Controls {
    public sealed partial class ZoneTab : Microsoft.UI.Xaml.Controls.Grid {
        public Zone TargetZone {
            get => (Zone)this.GetValue(TargetZoneProperty);
            set => this.SetValue(TargetZoneProperty, value);
        }
        public static readonly DependencyProperty TargetZoneProperty = DependencyProperty.Register(
            nameof(TargetZone), typeof(Zone), typeof(ZoneTab), new PropertyMetadata(null));

        public ZoneTab() {
            this.InitializeComponent();
        }

        private void OnTabEntered(object sender, PointerRoutedEventArgs args) => this.TargetZone.IsTabHovered = true;
        private void OnTabExited(object sender, PointerRoutedEventArgs args) => this.TargetZone.IsTabHovered = false;
        private void OnTabUnloaded(object sender, RoutedEventArgs args) => this.TargetZone.IsTabHovered = false;
        private void OnClose(object sender, RoutedEventArgs args) {
            this.TargetZone.IsTabHovered = false;
            this.TargetZone.IsAvailable = false;
        }

        private void OnToggle(object sender, RoutedEventArgs args) => this.TargetZone.IsExpanded = !this.TargetZone.IsExpanded;
        private void OnReveal(object sender, RoutedEventArgs args) => this.TargetZone.RequestReveal();
        private double LabelOpacity(bool expanded) => expanded || !this.TargetZone.CanCollapse ? 1 : 0.55;
        private int GetLabelSpan(bool canClose, bool canCollapse) => canClose ? 1 : canCollapse ? 2 : 3;
        private string ToggleGlyph(bool expanded) => expanded ? "\uE70D" : "\uE76C";
    }
}