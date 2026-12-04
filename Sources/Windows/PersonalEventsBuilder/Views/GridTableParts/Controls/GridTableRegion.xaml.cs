using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion : UserControl {
        public GridTableRegion() {
            this.InitializeComponent();
            this.DataContextChanged += (_, _) => this.ShowTable();
        }

        private void ShowTable() {
            this.Cells.Children.Clear();
            this.Cells.RowDefinitions.Clear();
            this.Cells.ColumnDefinitions.Clear();
            if (this.DataContext is not WinRt.ITable nt_table || nt_table.ColumnCount == 0) {
                return;
            }

            // Создаём столбцы и заголовок таблицы.
            int columns = nt_table.ColumnCount;
            int rows = nt_table.RowCount;
            this.Cells.RowDefinitions.Add(new RowDefinition());
            for (int column = 0; column < columns; column++) {
                this.Cells.ColumnDefinitions.Add(new ColumnDefinition());
                this.AddCell(0, column, nt_table.GetColumn(column).Title);
            }

            // Заполняем строки данных.
            var values = nt_table.ReadRange(0, 0, rows, columns);
            for (int row = 0; row < rows; row++) {
                this.Cells.RowDefinitions.Add(new RowDefinition());
                for (int column = 0; column < columns; column++) {
                    this.AddCell(row + 1, column, values[row * columns + column]);
                }
            }
        }

        private void AddCell(int row, int column, string text) {
            var cell = new GridTableCell { Text = text };
            Grid.SetRow(cell, row);
            Grid.SetColumn(cell, column);
            this.Cells.Children.Add(cell);
        }
    }
}