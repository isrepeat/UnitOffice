using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Controls {
    public sealed partial class FormField : UserControl, UDK.WinUI.Grid.Navigation.INavigationTarget, UDK.IDisposableBase {
        //
        // INavigationTarget
        //
        FrameworkElement UDK.WinUI.Grid.Navigation.INavigationTarget.FocusElement => this.Editor;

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
            get => this.Editor.IsReadOnly;
            set {
                this.Editor.IsReadOnly = value;
                this.Editor.Visibility = value ? Visibility.Collapsed : Visibility.Visible;
                this.ReadOnlyText.Visibility = value ? Visibility.Visible : Visibility.Collapsed;
            }
        }

        public string Value {
            get => this.Editor.Text;
            set => this.Editor.Text = value;
        }

        internal UDK.WinUI.Grid.GridArea NavigationBounds { get; set; }

        public FormField() {
            this.InitializeComponent();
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
            return !this.IsReadOnly && this.Editor.Focus(FocusState.Keyboard);
        }

        public void Deactivate() {
        }

        //
        // Internal
        //
        private static void OnCaptionChanged(DependencyObject sender, DependencyPropertyChangedEventArgs args) {
            var field = (FormField)sender;
            field.Header.Visibility = args.NewValue is string { Length: > 0 } ? Visibility.Visible : Visibility.Collapsed;
        }

        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            if (!this.IsReadOnly && !this.Editor.IsEditing && this.Editor.Focus(FocusState.Pointer)) {
                this.Editor.BeginEditing();
                args.Handled = true;
            }
        }
    }
}