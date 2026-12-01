using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed partial class CandidatesTable : UserControl {
        public UDK.WinUI.Grid.GridLayout? GridLayout {
            get => (UDK.WinUI.Grid.GridLayout?)this.GetValue(GridLayoutProperty);
            set => this.SetValue(GridLayoutProperty, value);
        }
        public static readonly DependencyProperty GridLayoutProperty = DependencyProperty.Register(
            nameof(GridLayout),
            typeof(UDK.WinUI.Grid.GridLayout),
            typeof(CandidatesTable),
            new PropertyMetadata(null, (sender, _) => ((CandidatesTable)sender).UpdateRowCount())
        );

        public IReadOnlyList<WinRt.ICandidateColumn>? PlaceholderColumns {
            get => (IReadOnlyList<WinRt.ICandidateColumn>?)this.GetValue(PlaceholderColumnsProperty);
            set => this.SetValue(PlaceholderColumnsProperty, value);
        }
        public static readonly DependencyProperty PlaceholderColumnsProperty = DependencyProperty.Register(
            nameof(PlaceholderColumns), typeof(IReadOnlyList<WinRt.ICandidateColumn>), typeof(CandidatesTable),
            new PropertyMetadata(null, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        public WinRt.ICandidateTable? Table {
            get => (WinRt.ICandidateTable?)this.GetValue(TableProperty);
            set => this.SetValue(TableProperty, value);
        }
        public static readonly DependencyProperty TableProperty = DependencyProperty.Register(
            nameof(Table), typeof(WinRt.ICandidateTable), typeof(CandidatesTable),
            new PropertyMetadata(null, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        internal CandidatesTableParts.CandidateTableItem[] TableItems { get; } = [new()];

        public bool ShowPlaceholders {
            get => (bool)this.GetValue(ShowPlaceholdersProperty);
            set => this.SetValue(ShowPlaceholdersProperty, value);
        }
        public static readonly DependencyProperty ShowPlaceholdersProperty = DependencyProperty.Register(
            nameof(ShowPlaceholders), typeof(bool), typeof(CandidatesTable),
            new PropertyMetadata(false, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        public CandidatesTable() {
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