using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.CandidatesTableParts {
    public sealed class CandidateTableItem {
        internal const int PlaceholderRows = 7;
        internal int RowCount { get; private set; }
        internal WinRt.ITable? Table { get; private set; }
        internal IReadOnlyList<WinRt.Model.TableColumn> Columns { get; private set; } = [];

        internal event System.EventHandler? Changed;

        internal void Update(WinRt.ITable? table, IReadOnlyList<WinRt.Model.TableColumn> placeholderColumns, bool showPlaceholders) {
            this.Table = table;
            this.Columns = table?.Columns ?? placeholderColumns;
            int displayedRows = table is null ? 0 : table.RowCount + 1;
            this.RowCount = this.Columns.Count == 0 ? 0 : System.Math.Max(displayedRows, showPlaceholders ? PlaceholderRows : 0);
            this.Changed?.Invoke(this, System.EventArgs.Empty);
        }
    }
}