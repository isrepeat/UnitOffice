namespace PersonalEventsBuilder.Views.TableViewParts {
    public sealed class TableCellContent {
        public bool ShowPlaceholder { get; }
        public string Value { get; }

        public TableCellContent(string value, bool showPlaceholder) {
            this.Value = value;
            this.ShowPlaceholder = showPlaceholder;
        }
    }
}