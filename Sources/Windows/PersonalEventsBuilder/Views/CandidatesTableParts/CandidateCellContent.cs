namespace PersonalEventsBuilder.Views.CandidatesTableParts {
    public sealed class CandidateCellContent {
        public bool ShowPlaceholder { get; }
        public string Value { get; }

        public CandidateCellContent(string value, bool showPlaceholder) {
            this.Value = value;
            this.ShowPlaceholder = showPlaceholder;
        }
    }
}