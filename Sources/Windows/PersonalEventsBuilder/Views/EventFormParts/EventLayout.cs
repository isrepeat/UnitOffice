using System.Linq;
using System.Collections.Generic;
using System.Windows.Input;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class EventLayout {
        public int RowCount { get; } = 1;

        public UDK.WinUI.Grid.ColumnExtent ColumnExtent { get; }

        public IReadOnlyList<PlacedFormField> Fields { get; }

        internal EventLayout() {
            this.Fields = [];
            this.ColumnExtent = new(0, 0, 0);
        }

        internal EventLayout(WinRt.IFormLayout nt_layout, ICommand removeDocumentCommand) {
            this.RowCount = nt_layout.RowCount;
            this.ColumnExtent = new(nt_layout.FirstColumn, nt_layout.LastColumn, nt_layout.Center);
            this.Fields = nt_layout.Fields.Select(nt_field => {
                var nt_position = nt_field.Position;
                return new PlacedFormField(nt_position, nt_field,
                    new(nt_position.Column, nt_position.Row, nt_position.Width, nt_position.Height), removeDocumentCommand);
            }).ToArray();
        }
    }

    public readonly struct PlacedFormField {
        public readonly WinRt.Model.FormPosition nt_position;
        public readonly UDK.WinUI.Grid.GridArea Bounds;
        public readonly WinRt.IPlacedFormField nt_placedFormField;
        internal readonly ICommand RemoveDocumentCommand;

        internal PlacedFormField(WinRt.Model.FormPosition nt_position, WinRt.IPlacedFormField nt_placedFormField, UDK.WinUI.Grid.GridArea bounds, ICommand removeDocumentCommand) {
            this.nt_position = nt_position;
            this.Bounds = bounds;
            this.nt_placedFormField = nt_placedFormField;
            this.RemoveDocumentCommand = removeDocumentCommand;
        }
    }
}