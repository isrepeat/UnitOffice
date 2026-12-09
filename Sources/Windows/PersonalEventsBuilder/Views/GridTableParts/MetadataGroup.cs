using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class MetadataGroup {
        public string Placeholder { get; }
        public List<MetadataLine> Lines { get; } = [];
        public Visibility PlaceholderVisibility => this.Lines.Count == 0 ? Visibility.Visible : Visibility.Collapsed;

        private MetadataGroup(string placeholder) {
            this.Placeholder = placeholder;
        }

        internal static IReadOnlyList<MetadataGroup> st_FromRow(WinRt.ITableRow? nt_source) {
            if (nt_source is not WinRt.candidates.ICandidateTableRow nt_row || nt_row.Extensions.Count == 0) {
                return [];
            }
            var place = new MetadataGroup("Місце ...");
            var duty = new MetadataGroup("ТВО ...");
            var person = new MetadataGroup("Доповідач ...");
            var documents = new MetadataGroup("Документи ...");
            foreach (var extension in nt_row.Extensions) {
                switch (extension) {
                    case WinRt.candidates.DeparturePlace nt_location:
                        place.Lines.Add(new MetadataLine("Місце", nt_location.Name));
                        break;
                    case WinRt.candidates.ActingDuty nt_actingDuty:
                        duty.Lines.Add(new MetadataLine("ТВО", nt_actingDuty.Position));
                        break;
                    case WinRt.candidates.ReportingPerson nt_reporter:
                        person.Lines.Add(new MetadataLine("Доповідач", $"{nt_reporter.Rank} {nt_reporter.Name}".Trim()));
                        break;
                    case WinRt.candidates.CandidateDocument nt_document:
                        var details = new List<string>();
                        if (nt_document.Number.Length > 0) {
                            details.Add("№ " + nt_document.Number);
                        }
                        if (nt_document.Date.Length > 0) {
                            details.Add(nt_document.Date);
                        }
                        documents.Lines.Add(new MetadataLine(nt_document.Kind, string.Join(" · ", details)));
                        break;
                    default:
                        throw new System.ArgumentException("Unknown candidate extension type.", nameof(extension));
                }
            }
            return [place, duty, person, documents];
        }
    }
}