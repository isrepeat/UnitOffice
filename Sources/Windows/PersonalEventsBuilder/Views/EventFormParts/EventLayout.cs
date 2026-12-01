using System.Linq;
using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class EventLayout {
        public int RowCount { get; } = 1;

        public UDK.WinUI.Grid.ColumnExtent ColumnExtent { get; }

        public WinRt.ICandidateTable? Candidates { get; }

        public IReadOnlyList<PlacedFormField> Fields { get; }

        internal EventLayout() {
            this.Fields = [];
            this.ColumnExtent = new(0, 0, 0);
        }

        internal EventLayout(WinRt.IFormLayout layout) {
            this.RowCount = layout.RowCount;
            this.ColumnExtent = new(layout.FirstColumn, layout.LastColumn, layout.Center);
            this.Candidates = layout.Candidates;
            this.Fields = layout.Fields.Select(field => {
                var position = field.Position;
                return new PlacedFormField(position, field,
                    new(position.Column, position.Row, position.Width, position.Height));
            }).ToArray();
        }
    }

    public readonly struct PlacedFormField {
        public readonly WinRt.FormPosition Position;
        public readonly UDK.WinUI.Grid.GridArea Bounds;
        public readonly WinRt.IPlacedFormField NativeField;

        internal PlacedFormField(WinRt.FormPosition position, WinRt.IPlacedFormField nativeField, UDK.WinUI.Grid.GridArea bounds) {
            this.Position = position;
            this.Bounds = bounds;
            this.NativeField = nativeField;
        }
    }
}