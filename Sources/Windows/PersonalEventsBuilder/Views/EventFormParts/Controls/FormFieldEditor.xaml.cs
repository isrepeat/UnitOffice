using Windows.System;
using Windows.UI.Core;

using Microsoft.UI.Input;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormFieldEditor : TextBox, UDK.IDisposableBase {
        internal event System.Action<string?>? InputFinished;

        public FormFieldEditor() {
            this.InitializeComponent();
            this.PreviewKeyDown += this.OnPreviewKeyDown;
        }

        internal bool BeginEditing(string text, FocusState focusState) {
            this.Text = text;
            if (!this.Focus(focusState)) {
                return false;
            }
            this.Select(this.Text.Length, 0);
            return true;
        }

        //
        // Internal
        //
        private void OnPreviewKeyDown(object sender, KeyRoutedEventArgs args) {
            switch (args.Key) {
                case VirtualKey.Escape:
                    args.Handled = true;
                    this.InputFinished?.Invoke(null);
                    break;
                case VirtualKey.Enter:
                    args.Handled = true;
                    if (InputKeyboardSource.GetKeyStateForCurrentThread(VirtualKey.Menu).HasFlag(CoreVirtualKeyStates.Down)) {
                        int caret = this.SelectionStart;
                        this.SelectedText = "\r";
                        this.Select(caret + 1, 0);
                    } else {
                        this.InputFinished?.Invoke(this.Text);
                    }
                    break;
            }
        }
    }
}