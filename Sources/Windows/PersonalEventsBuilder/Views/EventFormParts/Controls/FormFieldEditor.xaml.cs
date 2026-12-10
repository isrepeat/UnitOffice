using Windows.System;
using Windows.UI.Core;

using Microsoft.UI.Input;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormFieldEditor : TextBox {
        internal bool IsEditing { get; private set; }

        private string committedText = string.Empty;

        public FormFieldEditor() {
            this.InitializeComponent();
            this.GotFocus += (_, _) => {
                this.committedText = this.Text;
                VisualStateManager.GoToState(this, "FieldFocused", false);
                this.SelectAll();
            };
            this.LostFocus += (_, _) => {
                this.CommitInput();
                VisualStateManager.GoToState(this, "FieldUnfocused", false);
            };
            this.PreviewKeyDown += this.OnPreviewKeyDown;
        }

        private void OnPreviewKeyDown(object sender, KeyRoutedEventArgs args) {
            switch (args.Key) {
                case VirtualKey.F2:
                    if (!this.IsEditing) {
                        this.SetEditing(true);
                        this.Select(this.Text.Length, 0);
                    }
                    break;
                case VirtualKey.Escape:
                    this.Text = this.committedText;
                    this.SetEditing(false);
                    this.SelectAll();
                    break;
                case VirtualKey.Enter:
                    if (this.IsEditing && InputKeyboardSource.GetKeyStateForCurrentThread(VirtualKey.Menu).HasFlag(CoreVirtualKeyStates.Down)) {
                        int caret = this.SelectionStart;
                        this.SelectedText = "\r";
                        this.Select(caret + 1, 0);
                    } else {
                        this.CommitInput();
                        this.SelectAll();
                    }
                    break;
                default:
                    return;
            }
            args.Handled = true;
        }

        private void CommitInput() {
            this.committedText = this.Text;
            this.SetEditing(false);
        }

        private void SetEditing(bool editing) {
            if (this.IsEditing == editing) {
                return;
            }
            this.IsEditing = editing;
            VisualStateManager.GoToState(this, editing ? "EditText" : "QuickInput", false);
        }
    }
}