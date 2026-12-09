using System.Collections.Generic;

using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.GridTableParts {
    public sealed class MetadataGroup {
        public List<MetadataLine> Lines { get; } = [];
        public Visibility SeparatorVisibility { get; private set; }

        private MetadataGroup() {
        }

        internal static IReadOnlyList<MetadataGroup> st_FromRow(WinRt.ITableRow? nt_source) {
            if (nt_source is not WinRt.candidates.ICandidateTableRow nt_row || nt_row.Extensions.Count == 0) {
                return [];
            }
            var place = new MetadataGroup();
            var duty = new MetadataGroup();
            var person = new MetadataGroup();
            var documents = new MetadataGroup();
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
            List<MetadataGroup> groups = [place, duty, person, documents];
            groups.RemoveAll(group => { return group.Lines.Count == 0; });
            groups[0].SeparatorVisibility = Visibility.Collapsed;
            return groups;
        }
    }
}