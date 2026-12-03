using System;
using System.ComponentModel;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class GridTable : UserControl, INotifyPropertyChanged {
        //
        // INotifyPropertyChanged
        //
        public event PropertyChangedEventHandler? PropertyChanged;

        public UDK.WinUI.Grid.GridLayout Layout { get; } = new();
        public GridTableParts.CellValue[] Cells { get; private set; } = [];

        public GridTable() {
            this.InitializeComponent();
        }

        public void SetCells(string?[,] values) {
            ArgumentNullException.ThrowIfNull(values);
            int rows = values.GetLength(0);
            int columns = values.GetLength(1);
            var cells = new GridTableParts.CellValue[values.Length];
            for (int row = 0; row < rows; row++) {
                for (int column = 0; column < columns; column++) {
                    cells[row * columns + column] = new(new(column, row, 1, 1), values[row, column] ?? string.Empty);
                }
            }
            this.Layout.Rows.Count = rows;
            this.Layout.Columns.Count = columns;
            this.Cells = cells;
            this.PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(this.Cells)));
        }
    }
}