using System.ComponentModel;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl, INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public WinRt.ITable? Table {
            get => (WinRt.ITable?)this.GetValue(TableProperty);
            set => this.SetValue(TableProperty, value);
        }
        public static readonly DependencyProperty TableProperty = DependencyProperty.Register(
            nameof(Table),
            typeof(WinRt.ITable),
            typeof(GridTable),
            new PropertyMetadata(null, (sender, args) => ((GridTable)sender).UpdateTable((WinRt.ITable?)args.NewValue))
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

        private void UpdateTable(WinRt.ITable? nt_table) {
            int columns = nt_table?.ColumnCount ?? 0;
            int rows = nt_table is null || columns == 0 ? 0 : checked(nt_table.RowCount + 1);
            this.Regions = nt_table is null || columns == 0 ? [] : [new(nt_table, new(0, 0, columns, rows))];
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Regions)));
            this.Layout.Rows.Count = rows;
            this.Layout.Columns.Count = columns;
        }
    }
}