using System;

using Microsoft.UI.Xaml.Data;

namespace PersonalEventsBuilder.Convertors {
    public sealed class StringToLocalizedStringConvertor : IValueConverter {
        //
        // IValueConverter
        //
        public object Convert(object value, Type targetType, object parameter, string language) {
            return value is string text ? Localization.UiStrings.st_Get(text) : string.Empty;
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }
}