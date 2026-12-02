using System.Linq;
using System.Collections.Generic;
using System.Windows.Input;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class EventLayout {
        public int RowCount { get; } = 1;

        public WinRt.ITable? Candidates { get; }

        public UDK.WinUI.Grid.ColumnExtent ColumnExtent { get; }

        public IReadOnlyList<PlacedFormField> Fields { get; }

        internal EventLayout() {
            this.Fields = [];
            this.ColumnExtent = new(0, 0, 0);
        }

        internal EventLayout(WinRt.IFormLayout layout, ICommand removeDocumentCommand) {
            this.RowCount = layout.RowCount;
            this.ColumnExtent = new(layout.FirstColumn, layout.LastColumn, layout.Center);
            this.Candidates = layout.Candidates;
            this.Fields = layout.Fields.Select(field => {
                var position = field.Position;
                return new PlacedFormField(position, field,
                    new(position.Column, position.Row, position.Width, position.Height), removeDocumentCommand);
            }).ToArray();
        }
    }

    public readonly struct PlacedFormField {
        public readonly WinRt.Model.FormPosition Position;
        public readonly UDK.WinUI.Grid.GridArea Bounds;
        public readonly WinRt.IPlacedFormField NativeField;
        internal readonly ICommand RemoveDocumentCommand;

        internal PlacedFormField(WinRt.Model.FormPosition position, WinRt.IPlacedFormField nativeField, UDK.WinUI.Grid.GridArea bounds, ICommand removeDocumentCommand) {
            this.Position = position;
            this.Bounds = bounds;
            this.NativeField = nativeField;
            this.RemoveDocumentCommand = removeDocumentCommand;
        }
    }
}