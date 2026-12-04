using System.Windows.Input;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public readonly struct PlacedFormField {
        public readonly UDK.WinUI.Grid.GridArea Bounds;
        public readonly WinRt.IPlacedFormField nt_placedFormField;
        internal readonly ICommand RemoveDocumentCommand;

        internal PlacedFormField(WinRt.IPlacedFormField nt_placedFormField, UDK.WinUI.Grid.GridArea bounds, ICommand removeDocumentCommand) {
            this.Bounds = bounds;
            this.nt_placedFormField = nt_placedFormField;
            this.RemoveDocumentCommand = removeDocumentCommand;
        }
    }
}