using System.Linq;
using System.Collections.Generic;
using System.Windows.Input;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class EventLayout {
        public int RowCount { get; } = 1;

        public UDK.WinUI.Grid.ColumnExtent? ColumnExtent { get; }

        public IReadOnlyList<PlacedFormField> Fields { get; }

        internal EventLayout() {
            this.Fields = [];
            this.ColumnExtent = new UDK.WinUI.Grid.ColumnExtent(0, 0, 0);
        }

        internal EventLayout(WinRt.IGridLayout nt_layout, ICommand removeDocumentCommand) {
            var nt_extent = nt_layout.Extent;
            this.RowCount = nt_extent.RowCount;
            this.ColumnExtent = GridLayoutMapper.MapColumnExtent(nt_extent);
            this.Fields = nt_layout.Regions.Select(nt_region => {
                return new PlacedFormField(
                    (WinRt.IPlacedFormField)nt_region.Content,
                    GridLayoutMapper.MapBounds(nt_region.Bounds),
                    removeDocumentCommand
                );
            }).ToArray();
        }
    }
}