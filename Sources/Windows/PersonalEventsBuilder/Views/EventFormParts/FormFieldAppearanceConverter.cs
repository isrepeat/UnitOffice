using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Data;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class FormFieldAppearanceConverter : IValueConverter {
        //
        // IValueConverter
        //
        public object Convert(object value, Type targetType, object parameter, string language) {
            if (parameter is "Background") {
                var brushKey = value switch {
                    WinRt.enums.RegionId.FieldDocumentKind or WinRt.enums.RegionId.FieldDocumentNumber
                        or WinRt.enums.RegionId.FieldDocumentDate => "LowerFieldBrush",
                    _ => "EventFormFieldBrush",
                };
                return Application.Current.Resources[brushKey];
            }

            if (value is not WinRt.enums.RegionId nt_regionId) {
                return string.Empty;
            }
            string key = WinRt.EventBuilder.st_GetFormFieldCaptionKey(nt_regionId);
            return key.Length == 0 ? string.Empty : Localization.UiStrings.st_Get(key);
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }
}