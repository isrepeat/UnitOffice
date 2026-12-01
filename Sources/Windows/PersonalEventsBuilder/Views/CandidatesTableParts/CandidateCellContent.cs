namespace PersonalEventsBuilder.Views.CandidatesTableParts {
    public sealed class CandidateCellContent {
        public bool ShowPlaceholder { get; }
        public WinRt.ICandidateCell? Cell { get; }
        public string Value => this.Cell?.Text ?? string.Empty;

        public CandidateCellContent(WinRt.ICandidateCell? cell, bool showPlaceholder) {
            this.Cell = cell;
            this.ShowPlaceholder = showPlaceholder;
        }
    }
}