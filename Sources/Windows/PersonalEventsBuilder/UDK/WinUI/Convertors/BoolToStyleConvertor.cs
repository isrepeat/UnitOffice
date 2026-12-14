using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Data;

namespace UDK.WinUI.Convertors {
    public sealed class BoolToStyleConvertor : IValueConverter {
        public Style? FalseStyle { get; set; }
        public Style? TrueStyle { get; set; }

        //
        // IValueConverter
        //
        public object Convert(object value, Type targetType, object parameter, string language) {
            return (value is true ? this.TrueStyle : this.FalseStyle) ?? DependencyProperty.UnsetValue;
        }

        public object ConvertBack(object value, Type targetType, object parameter, string language) {
            throw new NotSupportedException();
        }
    }
}