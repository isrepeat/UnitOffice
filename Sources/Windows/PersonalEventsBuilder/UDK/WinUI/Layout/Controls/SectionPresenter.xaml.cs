using Microsoft.UI.Xaml;

namespace UDK.WinUI.Layout.Controls {
    public sealed partial class SectionPresenter : Microsoft.UI.Xaml.Controls.Grid {
        public Zone Zone { get; internal set; } = null!;
        public FrameworkElement SectionContent { get; internal set; } = null!;

        public SectionPresenter() {
            this.InitializeComponent();
        }
    }
}