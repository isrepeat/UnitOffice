using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class TableView : UserControl {
        public UDK.WinUI.Grid.GridLayout? GridLayout {
            get => (UDK.WinUI.Grid.GridLayout?)this.GetValue(GridLayoutProperty);
            set => this.SetValue(GridLayoutProperty, value);
        }
        public static readonly DependencyProperty GridLayoutProperty = DependencyProperty.Register(
            nameof(GridLayout),
            typeof(UDK.WinUI.Grid.GridLayout),
            typeof(TableView),
            new PropertyMetadata(null, (sender, _) => ((TableView)sender).UpdateRowCount())
        );

        public IReadOnlyList<WinRt.Model.TableColumn>? PlaceholderColumns {
            get => (IReadOnlyList<WinRt.Model.TableColumn>?)this.GetValue(PlaceholderColumnsProperty);
            set => this.SetValue(PlaceholderColumnsProperty, value);
        }
        public static readonly DependencyProperty PlaceholderColumnsProperty = DependencyProperty.Register(
            nameof(PlaceholderColumns), typeof(IReadOnlyList<WinRt.Model.TableColumn>), typeof(TableView),
            new PropertyMetadata(null, (sender, _) => ((TableView)sender).UpdateTable()));

        public WinRt.ITable? Table {
            get => (WinRt.ITable?)this.GetValue(TableProperty);
            set => this.SetValue(TableProperty, value);
        }
        public static readonly DependencyProperty TableProperty = DependencyProperty.Register(
            nameof(Table), typeof(WinRt.ITable), typeof(TableView),
            new PropertyMetadata(null, (sender, _) => ((TableView)sender).UpdateTable()));

        internal TableViewParts.TableViewItem[] TableItems { get; } = [new()];

        public bool ShowPlaceholders {
            get => (bool)this.GetValue(ShowPlaceholdersProperty);
            set => this.SetValue(ShowPlaceholdersProperty, value);
        }
        public static readonly DependencyProperty ShowPlaceholdersProperty = DependencyProperty.Register(
            nameof(ShowPlaceholders), typeof(bool), typeof(TableView),
            new PropertyMetadata(false, (sender, _) => ((TableView)sender).UpdateTable()));

        public TableView() {
            this.InitializeComponent();
        }

        private void UpdateTable() {
            this.TableItems[0].Update(this.Table, this.PlaceholderColumns ?? [], this.ShowPlaceholders);
            this.UpdateRowCount();
        }

        private void UpdateRowCount() {
            if (this.GridLayout is { } layout) {
                layout.Rows.Count = this.TableItems[0].RowCount;
            }
        }
    }
}