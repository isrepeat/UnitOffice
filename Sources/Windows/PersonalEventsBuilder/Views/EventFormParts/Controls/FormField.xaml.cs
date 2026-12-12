using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;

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
                this.IsTabStop = !value;
                this.ReadOnlyText.Visibility = value ? Visibility.Visible : Visibility.Collapsed;
                this.ValueArea.Visibility = value ? Visibility.Collapsed : Visibility.Visible;
                if (value) {
                    this.CloseEditor();
                }
            }
        }

        internal UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        private bool isReadOnly;
        private FormFieldEditor? activeEditor;

        public FormField() {
            this.InitializeComponent();
            this.KeyDown += this.OnFieldKeyDown;
            this.CharacterReceived += this.OnFieldCharacterReceived;
            this.Header.Visibility = Visibility.Collapsed;
            this.AddHandler(UIElement.DoubleTappedEvent, new DoubleTappedEventHandler(this.OnDoubleTapped), true);
        }

        //
        // INavigationTarget
        //
        public UDK.WinUI.Grid.GridArea GetNavigationBounds() {
            return this.NavigationBounds;
        }

        public bool TryActivate() {
            return !this.IsReadOnly && this.Focus(FocusState.Keyboard);
        }

        public void Deactivate() {
        }

        //
        // Internal
        //
        private void OnFieldKeyDown(object sender, KeyRoutedEventArgs args) {
            if (args.Key == VirtualKey.F2) {
                args.Handled = this.BeginEditing(this.Value, FocusState.Keyboard);
            }
        }

        private void OnFieldCharacterReceived(UIElement sender, CharacterReceivedRoutedEventArgs args) {
            if (!char.IsControl(args.Character)) {
                args.Handled = this.BeginEditing(args.Character.ToString(), FocusState.Keyboard);
            }
        }

        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            if (this.BeginEditing(this.Value, FocusState.Pointer)) {
                args.Handled = true;
            }
        }

        private bool BeginEditing(string text, FocusState focusState) {
            if (this.IsReadOnly || this.activeEditor != null) {
                return false;
            }

            // Поиск по имени загружает отложенный редактор только при начале ввода.
            var editor = (FormFieldEditor)this.FindName(nameof(this.Editor));
            this.activeEditor = editor;
            editor.InputFinished += this.OnInputFinished;
            this.Display.Visibility = Visibility.Collapsed;
            if (!editor.BeginEditing(text, focusState)) {
                this.CloseEditor();
                return false;
            }
            return true;
        }

        private void OnInputFinished(string? text) {
            if (text != null && !this.IsReadOnly && text != this.Value) {
                this.Value = text;
            }
            this.Focus(FocusState.Keyboard);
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
            this.activeEditor = null;
            editor.InputFinished -= this.OnInputFinished;
            this.Display.Visibility = Visibility.Visible;
            XamlMarkupHelper.UnloadObject(editor);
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