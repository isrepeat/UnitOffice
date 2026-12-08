using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class GridTableRowData : ITableTrack {
        //
        // ITableTrack
        //
        public int Units { get; }

        public WinRt.ITableRow? Source { get; }
        public IReadOnlyList<GridTableCellData> Cells { get; }

        public IReadOnlyList<string> Extensions { get; }
        public GridLength ExtensionHeight { get; }

        private GridTableRowData(int units, IReadOnlyList<int> widths, IReadOnlyList<string> values, WinRt.ITableRow? source) {
            this.Units = units;
            this.Source = source;
            var extensions = new List<string>();
            if (source is WinRt.candidates.ICandidateTableRow candidateRow) {
                foreach (var extension in candidateRow.Extensions) {
                    extensions.Add(st_FormatExtension(extension));
                }
            }
            this.Extensions = extensions;
            this.ExtensionHeight = new GridLength(extensions.Count, GridUnitType.Star);
            var cells = new GridTableCellData[widths.Count];
            for (int column = 0; column < cells.Length; column++) {
                cells[column] = new GridTableCellData(values[column], widths[column]);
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
                rows[row + 1] = new GridTableRowData(heights[row + 1], widths, source.Values, source);
            }
            return rows;
        }

        private static string st_FormatExtension(object extension) {
            switch (extension) {
                case WinRt.candidates.CandidateDocument document:
                    var parts = new List<string>();
                    if (document.Kind.Length > 0) {
                        parts.Add(document.Kind);
                    }
                    if (document.Number.Length > 0) {
                        parts.Add("№ " + document.Number);
                    }
                    if (document.Date.Length > 0) {
                        parts.Add(document.Date);
                    }
                    return string.Join(" · ", parts);
                case WinRt.candidates.ActingDuty duty:
                    return $"ТВО: {duty.Position}";
                case WinRt.candidates.ReportingPerson person:
                    return $"Доповідач: {person.Rank} {person.Name}".TrimEnd();
                case WinRt.candidates.DeparturePlace place:
                    return $"Місце вибуття: {place.Name}";
                default:
                    throw new System.ArgumentException("Unknown candidate extension type.", nameof(extension));
            }
        }
    }
}