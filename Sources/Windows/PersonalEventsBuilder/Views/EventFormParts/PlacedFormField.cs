using System.Windows.Input;

namespace PersonalEventsBuilder.Views.EventFormParts {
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