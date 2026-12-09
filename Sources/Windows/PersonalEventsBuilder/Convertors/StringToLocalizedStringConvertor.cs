using System;

using Microsoft.UI.Xaml.Data;

namespace PersonalEventsBuilder.Convertors {
    public sealed class StringToLocalizedStringConvertor : IValueConverter {
        //
        // IValueConverter
        //
        public object Convert(object value, Type targetType, object parameter, string language) {
            return value is string { Length: > 0 } key ? Localization.UiStrings.st_Get(key) : string.Empty;
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }
}