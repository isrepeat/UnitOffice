using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl {
        public UDK.WinUI.Grid.GridLayoutData? TableLayout {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(TableLayoutProperty);
            set => this.SetValue(TableLayoutProperty, value);
        }
        public static readonly DependencyProperty TableLayoutProperty = DependencyProperty.Register(
            nameof(TableLayout),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(GridTable),
            new PropertyMetadata(null)
        );

        public double ColumnWidth {
            get => this.Layout.ColumnAxis.Step;
            set => this.Layout.ColumnAxis.Step = value;
        }

        public UDK.WinUI.Grid.GridLayout Layout { get; } = new();

        public GridTable() {
            this.InitializeComponent();
        }
    }
}