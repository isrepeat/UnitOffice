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

        public IReadOnlyList<EventFormParts.FormColumn>? Columns {
            get => (IReadOnlyList<EventFormParts.FormColumn>?)this.GetValue(ColumnsProperty);
            set => this.SetValue(ColumnsProperty, value);
        }
        public static readonly DependencyProperty ColumnsProperty = DependencyProperty.Register(
            nameof(Columns), typeof(IReadOnlyList<EventFormParts.FormColumn>), typeof(CandidatesTable),
            new PropertyMetadata(null, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        public IReadOnlyList<IReadOnlyList<string>>? Rows {
            get => (IReadOnlyList<IReadOnlyList<string>>?)this.GetValue(RowsProperty);
            set => this.SetValue(RowsProperty, value);
        }
        public static readonly DependencyProperty RowsProperty = DependencyProperty.Register(
            nameof(Rows), typeof(IReadOnlyList<IReadOnlyList<string>>), typeof(CandidatesTable),
            new PropertyMetadata(null, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        internal CandidatesTableParts.Controls.CandidateTableItem[] TableItems { get; } = [new()];

        public bool ShowPlaceholders {
            get => (bool)this.GetValue(ShowPlaceholdersProperty);
            set => this.SetValue(ShowPlaceholdersProperty, value);
        }
        public static readonly DependencyProperty ShowPlaceholdersProperty = DependencyProperty.Register(
            nameof(ShowPlaceholders), typeof(bool), typeof(CandidatesTable),
            new PropertyMetadata(true, (sender, _) => ((CandidatesTable)sender).UpdateTable()));

        public CandidatesTable() {
            this.InitializeComponent();
        }

        private void UpdateTable() {
            this.TableItems[0].Update(this.Columns ?? [], this.Rows ?? [], this.ShowPlaceholders);
            this.UpdateRowCount();
        }

        private void UpdateRowCount() {
            if (this.GridLayout is { } layout) {
                layout.Rows.Count = this.TableItems[0].RowCount;
            }
        }
    }
}