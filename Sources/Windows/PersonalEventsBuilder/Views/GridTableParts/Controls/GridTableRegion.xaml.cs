using System.ComponentModel;
using System.Collections.Generic;

using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion : UserControl, INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public IReadOnlyList<GridTableRowData> Rows { get; private set; } = [];

        public GridTableRegion() {
            this.InitializeComponent();
            this.DataContextChanged += (_, args) => {
                this.Rows = args.NewValue is WinRt.IPresentedTable table ? GridTableRowData.FromTable(table) : [];
                this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Rows)));
            };
        }
    }
}