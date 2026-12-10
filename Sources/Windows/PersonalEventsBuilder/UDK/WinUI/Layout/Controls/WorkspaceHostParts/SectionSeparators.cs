using System.Linq;
using System.Collections.Generic;
using Microsoft.UI.Xaml;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class SectionSeparators {
        private readonly GridLength[] separatorHeights;
        private readonly Microsoft.UI.Xaml.Controls.Grid grid;
        private readonly Dictionary<int, int> priorities;
        private readonly List<(Zone Zone, int Track)> sections;

        internal SectionSeparators(
            Microsoft.UI.Xaml.Controls.Grid grid,
            List<(Zone Zone, int Track)> sections,
            Dictionary<int, int> priorities
        ) {
            this.grid = grid;
            this.sections = sections;
            this.priorities = priorities;
            this.separatorHeights = grid.RowDefinitions.Where((_, index) => index % 2 == 1).Select(row => row.Height).ToArray();
        }

        internal void Update() {
            var keep = new HashSet<int>();
            int previous = -1;
            foreach (var (section, track) in sections) {
                if (!section.IsShown) {
                    continue;
                }
                if (previous >= 0) {
                    // Один исходный разделитель обслуживает пару ближайших раскрытых зон.
                    int winner = Enumerable.Range(previous + 1, track - previous - 1).Where(i => i % 2 == 1)
                        .OrderByDescending(priorities.ContainsKey).ThenByDescending(i => priorities.GetValueOrDefault(i)).First();
                    keep.Add(winner);
                }
                previous = track;
            }
            for (int i = 1; i < sections[^1].Track; i += 2) {
                grid.RowDefinitions[i].Height = keep.Contains(i) ? this.separatorHeights[i / 2] : new GridLength(0);
                grid.Children[i].Visibility = keep.Contains(i) ? Visibility.Visible : Visibility.Collapsed;
            }
        }
    }
}