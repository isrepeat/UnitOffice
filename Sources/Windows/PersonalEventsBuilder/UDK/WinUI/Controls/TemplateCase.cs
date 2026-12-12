using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Controls {
    [ContentProperty(Name = nameof(ItemTemplate))]
    public sealed class TemplateCase {
        public Type Type { get; set; } = null!;
        public DataTemplate? ItemTemplate { get; set; }
        public DataTemplateSelector? Selector { get; set; }

        internal DataTemplate? Select(object item, DependencyObject? container) {
            if (this.ItemTemplate != null && this.Selector == null) {
                return this.ItemTemplate;
            }
            if (this.Selector != null && this.ItemTemplate == null) {
                return container == null
                    ? this.Selector.SelectTemplate(item)
                    : this.Selector.SelectTemplate(item, container);
            }
            throw new InvalidOperationException("Specify exactly one ItemTemplate or Selector per case.");
        }
    }
}