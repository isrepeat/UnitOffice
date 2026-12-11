using Windows.System;
using Windows.UI.Core;

using Microsoft.UI.Input;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormFieldEditor : TextBox, UDK.IDisposableBase {
        internal bool IsEditing { get; private set; }

        private string committedText = string.Empty;
        private static readonly InputCursor st_defaultCursor = InputSystemCursor.Create(InputSystemCursorShape.Arrow);
        private static readonly InputCursor st_editCursor = InputSystemCursor.Create(InputSystemCursorShape.IBeam);

        public FormFieldEditor() {
            this.InitializeComponent();
            this.ProtectedCursor = st_defaultCursor;
            this.GotFocus += (_, _) => {
                this.committedText = this.Text;
                this.SelectAll();
            };
            this.LostFocus += (_, _) => {
                this.CommitInput();
            };
            this.PreviewKeyDown += this.OnPreviewKeyDown;
        }

        internal void BeginEditing() {
            if (!this.IsEditing) {
                this.SetEditing(true);
                this.Select(this.Text.Length, 0);
            }
        }

        private void OnPreviewKeyDown(object sender, KeyRoutedEventArgs args) {
            switch (args.Key) {
                case VirtualKey.F2:
                    this.BeginEditing();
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
            this.ProtectedCursor = editing ? st_editCursor : st_defaultCursor;
            VisualStateManager.GoToState(this, editing ? "EditText" : "QuickInput", false);
        }
    }
}