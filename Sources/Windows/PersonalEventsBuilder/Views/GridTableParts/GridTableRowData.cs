using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed record MetadataLine(string Label, string Value) {
        public string Separator => this.Label.Length > 0 && this.Value.Length > 0 ? " · " : string.Empty;
    }

    public sealed class MetadataGroup {
        public string Placeholder { get; }
        public List<MetadataLine> Lines { get; } = [];
        public Visibility PlaceholderVisibility => this.Lines.Count == 0 ? Visibility.Visible : Visibility.Collapsed;

        private MetadataGroup(string placeholder) {
            this.Placeholder = placeholder;
        }

        internal static IReadOnlyList<MetadataGroup> st_FromRow(WinRt.ITableRow? source) {
            if (source is not WinRt.candidates.ICandidateTableRow row || row.Extensions.Count == 0) {
                return [];
            }
            var place = new MetadataGroup("Місце ...");
            var duty = new MetadataGroup("ТВО ...");
            var person = new MetadataGroup("Доповідач ...");
            var documents = new MetadataGroup("Документи ...");
            foreach (var extension in row.Extensions) {
                switch (extension) {
                    case WinRt.candidates.DeparturePlace location:
                        place.Lines.Add(new MetadataLine("Місце", location.Name));
                        break;
                    case WinRt.candidates.ActingDuty actingDuty:
                        duty.Lines.Add(new MetadataLine("ТВО", actingDuty.Position));
                        break;
                    case WinRt.candidates.ReportingPerson reporter:
                        person.Lines.Add(new MetadataLine("Доповідач", $"{reporter.Rank} {reporter.Name}".Trim()));
                        break;
                    case WinRt.candidates.CandidateDocument document:
                        var details = new List<string>();
                        if (document.Number.Length > 0) {
                            details.Add("№ " + document.Number);
                        }
                        if (document.Date.Length > 0) {
                            details.Add(document.Date);
                        }
                        documents.Lines.Add(new MetadataLine(document.Kind, string.Join(" · ", details)));
                        break;
                    default:
                        throw new System.ArgumentException("Unknown candidate extension type.", nameof(extension));
                }
            }
            return [place, duty, person, documents];
        }
    }

    public sealed class GridTableRowData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public WinRt.ITableRow? Source { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }

        public IReadOnlyList<MetadataGroup> Extensions { get; }
        public bool IsHeader => this.Source is null;
        public bool IsEven { get; }
        public GridLength ExtensionHeight { get; }

        private GridTableRowData(int units, IReadOnlyList<int> widths, IReadOnlyList<string> values, WinRt.ITableRow? source, bool isEven = false) {
            this.Units = units;
            this.Source = source;
            this.IsEven = isEven;
            this.Extensions = MetadataGroup.st_FromRow(source);
            this.ExtensionHeight = new GridLength(this.Extensions.Count == 0 ? 0 : 1, GridUnitType.Star);
            var cells = new GridTableCellData[widths.Count];
            for (int column = 0; column < cells.Length; column++) {
                cells[column] = new GridTableCellData(values[column], widths[column], source is null);
            }
            this.Cells = cells;
        }

        internal static IReadOnlyList<GridTableRowData> FromTable(WinRt.IPresentedTable presentation) {
            var table = presentation.Data;
            var widths = presentation.ColumnWidthsInGridUnits;
            var heights = presentation.RowHeightsInGridUnits;
            var rows = new GridTableRowData[table.RowCount + 1];
            var titles = new string[table.ColumnCount];
            for (int column = 0; column < titles.Length; column++) {
                titles[column] = table.GetColumn(column).Title;
            }
            rows[0] = new GridTableRowData(heights[0], widths, titles, null);
            for (int row = 0; row < table.RowCount; row++) {
                var source = table.GetRow(row);
                rows[row + 1] = new GridTableRowData(heights[row + 1], widths, source.Values, source, (row + 1) % 2 == 0);
            }
            return rows;
        }
    }
}