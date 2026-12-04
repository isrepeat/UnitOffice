using System.ComponentModel;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl, INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public WinRt.IGridLayout? TableLayout {
            get => (WinRt.IGridLayout?)this.GetValue(TableLayoutProperty);
            set => this.SetValue(TableLayoutProperty, value);
        }
        public static readonly DependencyProperty TableLayoutProperty = DependencyProperty.Register(
            nameof(TableLayout),
            typeof(WinRt.IGridLayout),
            typeof(GridTable),
            new PropertyMetadata(null, (sender, args) => ((GridTable)sender).UpdateLayout((WinRt.IGridLayout?)args.NewValue))
        );

        public double ColumnWidth {
            get => this.Layout.Columns.Step;
            set => this.Layout.Columns.Step = value;
        }

        public UDK.WinUI.Grid.GridLayout Layout { get; } = new();
        public GridTableParts.TableRegionData[] Regions { get; private set; } = [];

        public GridTable() {
            this.InitializeComponent();
        }

        private void UpdateLayout(WinRt.IGridLayout? nt_layout) {
            var nt_extent = nt_layout?.Extent ?? default;
            var nt_regions = nt_layout?.Regions;
            var regions = new GridTableParts.TableRegionData[nt_regions?.Count ?? 0];
            for (int index = 0; index < regions.Length; index++) {
                var nt_region = nt_regions![index];
                regions[index] = new GridTableParts.TableRegionData(
                    (WinRt.ITable)nt_region.Content,
                    GridLayoutMapper.MapBounds(nt_region.Bounds)
                );
            }
            this.Regions = regions;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Regions)));
            this.Layout.Rows.Count = nt_extent.RowCount;
            this.Layout.Columns.Count = nt_extent.ColumnCount;
            this.Layout.Columns.Extent = GridLayoutMapper.MapColumnExtent(nt_extent);
        }
    }
}