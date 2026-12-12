using System.Windows.Input;
using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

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

        public EventForm() {
            this.InitializeComponent();
        }

        //
        // INavigationSurface
        //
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
        private void OnFieldLoaded(object sender, RoutedEventArgs args) {
            var field = (EventFormParts.Controls.FormField)sender;
            WinRt.IFormField? nt_formField = null;
            field.DataContextChanged += OnDataContextChanged;
            field.Unloaded += OnUnloaded;
            Observe(field.DataContext as WinRt.IFormField);
            if (nt_formField != null) {
                field.Value = nt_formField.Value;
            }

            void Observe(WinRt.IFormField? nt_source) {
                if (nt_formField != null) {
                    nt_formField.ValueChanged -= OnValueChanged;
                }
                nt_formField = nt_source;
                if (nt_formField != null) {
                    nt_formField.ValueChanged += OnValueChanged;
                }
            }

            void OnValueChanged(object? sender, string value) {
                field.Value = value;
            }

            void OnDataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args) {
                Observe(args.NewValue as WinRt.IFormField);
            }

            void OnUnloaded(object sender, RoutedEventArgs args) {
                Observe(null);
                field.Unloaded -= OnUnloaded;
                field.DataContextChanged -= OnDataContextChanged;
            }
        }
    }
}