using System.Windows.Input;
using System.Collections.Generic;

using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;

namespace PersonalEventsBuilder.Views {
    public sealed partial class EventForm : UDK.WinUI.Grid.Controls.GridSectionBase, UDK.WinUI.Grid.Navigation.INavigationSurface {
        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(GridLayoutDataProperty);
            set => this.SetValue(GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(EventForm),
            new PropertyMetadata(null)
        );

        public ICommand? OnAddDocumentCommand {
            get => (ICommand?)this.GetValue(OnAddDocumentCommandProperty);
            set => this.SetValue(OnAddDocumentCommandProperty, value);
        }
        public static readonly DependencyProperty OnAddDocumentCommandProperty = DependencyProperty.Register(
            nameof(OnAddDocumentCommand), typeof(ICommand), typeof(EventForm), new PropertyMetadata(null));

        private readonly EventFormParts.Controls.FormFieldEditor formFieldEditor = new();

        public EventForm() {
            this.InitializeComponent();
            this.AddHandler(UIElement.DoubleTappedEvent, new DoubleTappedEventHandler(this.OnDoubleTapped), true);
        }

        //
        // INavigationSurface
        //
        public bool HandleKey(UDK.WinUI.Grid.Navigation.INavigationTarget target, VirtualKey key) {
            return key == VirtualKey.F2 && target is EventFormParts.Controls.FormField field &&
                field.BeginEditing(this.formFieldEditor, field.Value, FocusState.Keyboard);
        }

        public bool HandleCharacter(UDK.WinUI.Grid.Navigation.INavigationTarget target, char character) {
            return !char.IsControl(character) && target is EventFormParts.Controls.FormField field &&
                field.BeginEditing(this.formFieldEditor, character.ToString(), FocusState.Keyboard);
        }

        public bool AllowsMove(UDK.WinUI.Grid.Navigation.enums.NavigationDirection direction, long axisOffset) {
            if (direction == UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Left || direction == UDK.WinUI.Grid.Navigation.enums.NavigationDirection.Right) {
                return axisOffset == 0;
            }
            return true;
        }

        public IEnumerable<UDK.WinUI.Grid.Navigation.INavigationTarget> EnumerateNavigationTargets() {
            foreach (var (bounds, element) in this.FieldCanvas.GetRealizedRegions()) {
                if (element is EventFormParts.Controls.FormField { IsReadOnly: false } formField) {
                    formField.NavigationBounds = bounds;
                    yield return formField;
                }
            }
        }

        //
        // Internal
        //
        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            var source = args.OriginalSource as DependencyObject;
            while (source != null && source != this) {
                if (source is EventFormParts.Controls.FormField field) {
                    if (field.BeginEditing(this.formFieldEditor, field.Value, FocusState.Pointer)) {
                        args.Handled = true;
                    }
                    return;
                }
                source = VisualTreeHelper.GetParent(source);
            }
        }
    }
}