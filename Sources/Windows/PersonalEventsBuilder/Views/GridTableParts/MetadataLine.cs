namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class MetadataLine {
        public string Label { get; }
        public string Value { get; }
        public string Separator => this.Label.Length > 0 && this.Value.Length > 0 ? " · " : string.Empty;

        public MetadataLine(string label, string value) {
            this.Label = label;
            this.Value = value;
        }
    }
}