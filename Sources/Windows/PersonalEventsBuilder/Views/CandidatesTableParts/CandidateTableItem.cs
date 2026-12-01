using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.CandidatesTableParts {
    public sealed class CandidateTableItem {
        internal const int PlaceholderRows = 7;
        internal int RowCount { get; private set; }
        internal WinRt.ICandidateTable? Table { get; private set; }
        internal IReadOnlyList<WinRt.ICandidateColumn> Columns { get; private set; } = [];

        internal event System.EventHandler? Changed;

        internal void Update(WinRt.ICandidateTable? table, IReadOnlyList<WinRt.ICandidateColumn> placeholderColumns, bool showPlaceholders) {
            this.Table = table;
            this.Columns = table?.Columns ?? placeholderColumns;
            int dataRows = table is null ? 0 : table.Rows.Count + 1;
            this.RowCount = this.Columns.Count == 0 ? 0 : System.Math.Max(dataRows, showPlaceholders ? PlaceholderRows : 0);
            this.Changed?.Invoke(this, System.EventArgs.Empty);
        }
    }
}