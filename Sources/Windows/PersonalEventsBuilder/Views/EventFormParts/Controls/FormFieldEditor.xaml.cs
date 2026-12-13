using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormFieldEditor : TextBox, UDK.IDisposableBase {
        internal bool IsQuickInput { get; private set; }

        public FormFieldEditor() {
            this.InitializeComponent();
        }

        internal bool BeginEditing(string text, FocusState focusState, bool quickInput) {
            this.ApplyTemplate();
            this.SetQuickInput(quickInput);
            this.Text = text;
            if (!this.Focus(focusState)) {
                return false;
            }
            this.Select(this.Text.Length, 0);
            return true;
        }

        internal bool TryEditText() {
            if (!this.IsQuickInput) {
                return false;
            }
            this.SetQuickInput(false);
            this.Select(this.Text.Length, 0);
            return true;
        }

        internal void InsertLineBreak() {
            int caret = this.SelectionStart;
            this.SelectedText = "\r";
            this.Select(caret + 1, 0);
        }

        //
        // Internal
        //
        private void OnQuickValueSizeChanged(object sender, SizeChangedEventArgs args) {
            if (this.GetTemplateChild("QuickValue") is ScrollViewer viewer) {
                viewer.ChangeView(null, viewer.ScrollableHeight, null, true);
            }
        }

        private void SetQuickInput(bool quickInput) {
            this.IsQuickInput = quickInput;
            VisualStateManager.GoToState(this, quickInput ? "QuickInput" : "EditText", false);
        }
    }
}