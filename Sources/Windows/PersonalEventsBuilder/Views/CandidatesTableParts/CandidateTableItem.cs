using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.CandidatesTableParts {
    public sealed class CandidateTableItem {
        internal const int PlaceholderRows = 7;
        internal int RowCount { get; private set; }
        internal IReadOnlyList<IReadOnlyList<string>> Rows { get; private set; } = [];
        internal IReadOnlyList<EventFormParts.FormColumn> Columns { get; private set; } = [];

        internal event System.EventHandler? Changed;

        internal void Update(IReadOnlyList<EventFormParts.FormColumn> columns, IReadOnlyList<IReadOnlyList<string>> rows, bool showPlaceholders) {
            this.Columns = columns;
            this.Rows = rows;
            this.RowCount = columns.Count == 0 ? 0 : System.Math.Max(rows.Count, showPlaceholders ? PlaceholderRows : 0);
            this.Changed?.Invoke(this, System.EventArgs.Empty);
        }
    }
}