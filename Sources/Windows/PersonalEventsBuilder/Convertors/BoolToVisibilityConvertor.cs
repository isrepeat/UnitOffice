using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Data;

namespace PersonalEventsBuilder.Convertors {
    public sealed class BoolToVisibilityConvertor : IValueConverter {
        //
        // IValueConverter
        //
        public object Convert(object value, Type targetType, object parameter, string language) {
            return value is true ? Visibility.Visible : Visibility.Collapsed;
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }
}