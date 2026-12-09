using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Data;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views {
    public sealed class FormFieldAppearanceConverter : IValueConverter {
        public object Convert(object value, Type targetType, object parameter, string language) {
            if (parameter is "Background") {
                var brushKey = value switch {
                    WinRt.enums.RegionId.FieldDocumentKind or WinRt.enums.RegionId.FieldDocumentNumber
                        or WinRt.enums.RegionId.FieldDocumentDate => "LowerFieldBrush",
                    _ => "EventFormFieldBrush",
                };
                return Application.Current.Resources[brushKey];
            }

            if (value is not WinRt.enums.RegionId regionId) {
                return string.Empty;
            }
            string key = WinRt.EventBuilder.st_GetFormFieldCaptionKey(regionId);
            return key.Length == 0 ? string.Empty : Localization.UiStrings.st_Get(key);
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }

    public sealed partial class EventForm : UserControl {
        public UDK.WinUI.Grid.GridAxesDesc? GridAxesDesc {
            get => (UDK.WinUI.Grid.GridAxesDesc?)this.GetValue(st_GridAxesDescProperty);
            set => this.SetValue(st_GridAxesDescProperty, value);
        }
        public static readonly DependencyProperty st_GridAxesDescProperty = DependencyProperty.Register(
            nameof(GridAxesDesc),
            typeof(UDK.WinUI.Grid.GridAxesDesc),
            typeof(EventForm),
            new PropertyMetadata(null)
        );

        public UDK.WinUI.Grid.GridLayoutData? GridLayoutData {
            get => (UDK.WinUI.Grid.GridLayoutData?)this.GetValue(st_GridLayoutDataProperty);
            set => this.SetValue(st_GridLayoutDataProperty, value);
        }
        public static readonly DependencyProperty st_GridLayoutDataProperty = DependencyProperty.Register(
            nameof(GridLayoutData),
            typeof(UDK.WinUI.Grid.GridLayoutData),
            typeof(EventForm),
            new PropertyMetadata(null)
        );

        public EventForm() {
            this.InitializeComponent();
        }
    }
}