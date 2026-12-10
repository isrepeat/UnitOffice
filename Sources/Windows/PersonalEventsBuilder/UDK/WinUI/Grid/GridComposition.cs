using System.Collections.Generic;

using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Grid {
    public sealed class GridComposition {
        public Orientation SectionOrientation { get; }

        public SharedGridAxis RowAxis { get; }

        public SharedGridAxis ColumnAxis { get; }

        private readonly List<Controls.GridCanvas> sections = [];
        public IReadOnlyList<Controls.GridCanvas> Sections {
            get {
                return this.sections;
            }
        }

        public GridComposition(SharedGridAxis columnAxis, SharedGridAxis rowAxis, Orientation sectionOrientation = Orientation.Vertical) {
            System.ArgumentNullException.ThrowIfNull(columnAxis);
            System.ArgumentNullException.ThrowIfNull(rowAxis);
            this.ColumnAxis = columnAxis;
            this.RowAxis = rowAxis;
            this.SectionOrientation = sectionOrientation;
        }

        internal void Register(Controls.GridCanvas gridCanvas) {
            int index = this.sections.FindIndex(existing => {
                return existing.Section!.CompositionOrder > gridCanvas.Section!.CompositionOrder;
            });
            this.sections.Insert(index < 0 ? this.sections.Count : index, gridCanvas);
        }

        internal void Unregister(Controls.GridCanvas gridCanvas) {
            this.sections.Remove(gridCanvas);
        }
    }
}