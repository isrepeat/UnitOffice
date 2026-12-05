using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.GridTableParts.Controls {
    public sealed partial class GridTableRegion : UserControl {
        public GridTableRegion() {
            this.InitializeComponent();
            this.DataContextChanged += (_, _) => this.ShowTable();
        }

        private void ShowTable() {
            this.RootGrid.Children.Clear();
            this.RootGrid.RowDefinitions.Clear();
            this.RootGrid.ColumnDefinitions.Clear();
            if (this.DataContext is not WinRt.IPresentedTable nt_presentedTable) {
                return;
            }

            // Создаём столбцы и заголовок таблицы.
            var nt_table = nt_presentedTable.Data;
            int columns = nt_table.ColumnCount;
            int rows = nt_table.RowCount;
            foreach (int height in nt_presentedTable.RowHeightsInGridUnits) {
                this.RootGrid.RowDefinitions.Add(new RowDefinition {
                    Height = new GridLength(height, GridUnitType.Star),
                });
            }
            var columnWidths = nt_presentedTable.ColumnWidthsInGridUnits;
            for (int column = 0; column < columns; column++) {
                this.RootGrid.ColumnDefinitions.Add(new ColumnDefinition {
                    Width = new GridLength(columnWidths[column], GridUnitType.Star),
                });
                this.AddCell(0, column, nt_table.GetColumn(column).Title);
            }

            // Заполняем строки данных.
            var values = nt_table.ReadRange(0, 0, rows, columns);
            for (int row = 0; row < rows; row++) {
                for (int column = 0; column < columns; column++) {
                    this.AddCell(row + 1, column, values[row * columns + column]);
                }
            }
        }

        private void AddCell(int row, int column, string text) {
            var cell = new GridTableCell { Text = text };
            Grid.SetRow(cell, row);
            Grid.SetColumn(cell, column);
            this.RootGrid.Children.Add(cell);
        }
    }
}