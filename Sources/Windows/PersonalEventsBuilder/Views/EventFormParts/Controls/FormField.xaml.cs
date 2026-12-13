using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Automation;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormField : UserControl, UDK.WinUI.Grid.Navigation.INavigationTarget, UDK.IDisposableBase {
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

        internal UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        private bool isReadOnly;
        private Control? returnFocus;
        private FormFieldEditor? activeEditor;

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
        // Internal
        //
        internal bool BeginEditing(FormFieldEditor formFieldEditor, string text, FocusState focusState) {
            if (this.IsReadOnly || !this.IsLoaded || formFieldEditor.Parent != null) {
                return false;
            }

            // Область значения задаёт размеры и положение общего редактора формы.
            this.returnFocus = FocusManager.GetFocusedElement(this.XamlRoot) as Control;
            this.activeEditor = formFieldEditor;
            this.Unloaded += this.OnFieldUnloaded;
            this.DataContextChanged += this.OnFieldDataContextChanged;
            formFieldEditor.InputFinished += this.OnInputFinished;
            formFieldEditor.LostFocus += this.OnEditorLostFocus;
            AutomationProperties.SetName(formFieldEditor, this.Caption);
            this.Display.Visibility = Visibility.Collapsed;
            this.ValueArea.Children.Add(formFieldEditor);
            if (!formFieldEditor.BeginEditing(text, focusState)) {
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

        private void OnInputFinished(string? text) {
            if (text != null && !this.IsReadOnly && text != this.Value) {
                this.Value = text;
            }
            if (this.returnFocus?.Focus(FocusState.Keyboard) != true) {
                this.CloseEditor();
            }
        }

        private void OnEditorLostFocus(object sender, RoutedEventArgs args) {
            if (ReferenceEquals(sender, this.activeEditor)) {
                this.CloseEditor();
            }
        }

        private void CloseEditor() {
            if (this.activeEditor is not { } editor) {
                return;
            }
            this.returnFocus = null;
            this.activeEditor = null;
            this.Unloaded -= this.OnFieldUnloaded;
            this.DataContextChanged -= this.OnFieldDataContextChanged;
            editor.InputFinished -= this.OnInputFinished;
            editor.LostFocus -= this.OnEditorLostFocus;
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