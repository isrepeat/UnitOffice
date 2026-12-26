using System.Windows.Input;
using Windows.UI.Core;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;
using Microsoft.UI.Input;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormField :
        UserControl,
        UDK.WinUI.Grid.Navigation.INavigationTarget,
        UDK.IDisposableBase {
        //
        // INavigationTarget
        //
        FrameworkElement UDK.WinUI.Grid.Navigation.INavigationTarget.FocusElement => this.ValueArea;

        public string Value {
            get => (string)this.GetValue(ValueProperty);
            set => this.SetValue(ValueProperty, value);
        }
        public static readonly DependencyProperty ValueProperty = DependencyProperty.Register(
            nameof(Value), typeof(string), typeof(FormField), new PropertyMetadata(string.Empty, OnValueChanged));

        public string Caption {
            get => (string)this.GetValue(CaptionProperty);
            set => this.SetValue(CaptionProperty, value);
        }
        public static readonly DependencyProperty CaptionProperty = DependencyProperty.Register(
            nameof(Caption), typeof(string), typeof(FormField), new PropertyMetadata(string.Empty, OnCaptionChanged));

        public Brush? FieldBrush {
            get => (Brush?)this.GetValue(FieldBrushProperty);
            set => this.SetValue(FieldBrushProperty, value);
        }
        public static readonly DependencyProperty FieldBrushProperty = DependencyProperty.Register(
            nameof(FieldBrush), typeof(Brush), typeof(FormField), new PropertyMetadata(null));

        private bool isReadOnly;
        public bool IsReadOnly {
            get => this.isReadOnly;
            set {
                this.isReadOnly = value;
                this.ReadOnlyText.Visibility = value ? Visibility.Visible : Visibility.Collapsed;
                this.ValueArea.Visibility = value ? Visibility.Collapsed : Visibility.Visible;
                if (value) {
                    this.CloseEditor();
                }
            }
        }

        private bool triggersCandidateSearch;
        public bool TriggersCandidateSearch {
            get => this.triggersCandidateSearch;
            set {
                this.triggersCandidateSearch = value;
                VisualStateManager.GoToState(this, value ? "CandidateSearchField" : "RegularField", false);
            }
        }

        public object? ConfirmParameter { get; set; }
        public UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        private Control? returnFocus;
        private FormFieldEditor? activeEditor;

        public ICommand? OnConfirmFieldCommand { get; set; }

        public FormField() {
            this.InitializeComponent();
            this.Header.Visibility = Visibility.Collapsed;
        }

        //
        // INavigationTarget
        //
        public UDK.WinUI.Grid.GridArea GetNavigationBounds() {
            return this.NavigationBounds;
        }

        public bool TryActivate() {
            return !this.IsReadOnly && this.IsLoaded;
        }

        public void Deactivate() {
        }

        //
        // Api
        //
        public void ConfirmInput() {
            if (this.activeEditor is { } editor) {
                this.FinishInput(editor.Text, restoreFocus: false);
            }
        }

        public bool HandleKey(FormFieldEditor formFieldEditor, VirtualKey key) {
            if (this.IsReadOnly) {
                return false;
            }

            switch (key) {
                case VirtualKey.F2:
                    return this.BeginEditing(formFieldEditor, FocusState.Keyboard);
                case VirtualKey.Delete when this.activeEditor == null || this.activeEditor.IsQuickInput:
                    this.FinishInput(string.Empty);
                    return true;
                case VirtualKey.Escape when this.activeEditor != null:
                    this.FinishInput(null);
                    return true;
                case VirtualKey.Enter when this.activeEditor != null:
                    if (InputKeyboardSource.GetKeyStateForCurrentThread(VirtualKey.Menu).HasFlag(CoreVirtualKeyStates.Down)) {
                        this.activeEditor.InsertLineBreak();
                    } else {
                        this.FinishInput(this.activeEditor.Text);
                    }
                    return true;
                case VirtualKey.Enter when this.TriggersCandidateSearch:
                    return this.ConfirmField();
                default:
                    return false;
            }
        }

        public bool HandleCharacter(FormFieldEditor formFieldEditor, char character) {
            return !char.IsControl(character) && this.OpenEditor(formFieldEditor, character.ToString(), FocusState.Keyboard, quickInput: true);
        }

        public bool BeginEditing(FormFieldEditor formFieldEditor, FocusState focusState) {
            if (this.activeEditor != null) {
                return this.activeEditor.TryEditText();
            }
            return this.OpenEditor(formFieldEditor, this.Value, focusState, quickInput: false);
        }

        //
        // Internal
        //
        private bool OpenEditor(FormFieldEditor formFieldEditor, string text, FocusState focusState, bool quickInput) {
            if (this.IsReadOnly || !this.IsLoaded || formFieldEditor.Parent != null) {
                return false;
            }

            // Область значения задаёт размеры и положение общего редактора формы.
            this.returnFocus = FocusManager.GetFocusedElement(this.XamlRoot) as Control;
            this.activeEditor = formFieldEditor;
            this.Unloaded += this.OnFieldUnloaded;
            this.DataContextChanged += this.OnFieldDataContextChanged;
            formFieldEditor.PreviewKeyDown += this.OnEditorPreviewKeyDown;
            formFieldEditor.LostFocus += this.OnEditorLostFocus;
            AutomationProperties.SetName(formFieldEditor, this.Caption);
            this.Display.Visibility = Visibility.Collapsed;
            this.ValueArea.Children.Add(formFieldEditor);
            if (!formFieldEditor.BeginEditing(text, focusState, quickInput)) {
                this.CloseEditor();
                return false;
            }
            return true;
        }

        private void OnFieldUnloaded(object sender, RoutedEventArgs args) {
            this.CloseEditor();
        }

        private void OnFieldDataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args) {
            this.CloseEditor();
        }

        private void OnEditorPreviewKeyDown(object sender, KeyRoutedEventArgs args) {
            if (sender is FormFieldEditor editor && this.HandleKey(editor, args.Key)) {
                args.Handled = true;
            }
        }

        private void OnEditorLostFocus(object sender, RoutedEventArgs args) {
            if (this.activeEditor is { } editor && ReferenceEquals(sender, editor)) {
                this.FinishInput(editor.IsQuickInput || this.TriggersCandidateSearch ? editor.Text : null, restoreFocus: false);
            }
        }

        private void FinishInput(string? confirmedText, bool restoreFocus = true) {
            var target = this.returnFocus;
            this.CloseEditor();
            if (confirmedText != null && !this.IsReadOnly) {
                if (confirmedText != this.Value) {
                    this.Value = confirmedText;
                }
                this.ConfirmField();
            }
            if (restoreFocus) {
                target?.Focus(FocusState.Keyboard);
            }
        }

        private bool ConfirmField() {
            if (!this.TriggersCandidateSearch || this.OnConfirmFieldCommand is not { } command || !command.CanExecute(this.ConfirmParameter)) {
                return false;
            }
            command.Execute(this.ConfirmParameter);
            return true;
        }

        private void CloseEditor() {
            if (this.activeEditor is not { } editor) {
                return;
            }
            this.returnFocus = null;
            this.activeEditor = null;
            editor.LostFocus -= this.OnEditorLostFocus;
            editor.PreviewKeyDown -= this.OnEditorPreviewKeyDown;
            this.DataContextChanged -= this.OnFieldDataContextChanged;
            this.Unloaded -= this.OnFieldUnloaded;
            this.ValueArea.Children.Remove(editor);
            editor.Text = string.Empty;
            AutomationProperties.SetName(editor, string.Empty);
            this.Display.Visibility = Visibility.Visible;
        }

        private static void OnValueChanged(DependencyObject sender, DependencyPropertyChangedEventArgs args) {
            if (((FormField)sender).activeEditor is { } editor) {
                editor.Text = (string)args.NewValue;
            }
        }

        private static void OnCaptionChanged(DependencyObject sender, DependencyPropertyChangedEventArgs args) {
            var field = (FormField)sender;
            field.Header.Visibility = args.NewValue is string { Length: > 0 } ? Visibility.Visible : Visibility.Collapsed;
        }
    }
}