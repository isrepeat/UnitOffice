using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Controls {
    [ContentProperty(Name = nameof(Template))]
    public sealed class TemplateCase {
        public Type Type { get; set; } = null!;
        public DataTemplate? Template { get; set; }
        public DataTemplateSelector? Selector { get; set; }

        internal DataTemplate? Select(object item, DependencyObject? container) {
            if (this.Template != null && this.Selector == null) {
                return this.Template;
            }
            if (this.Selector != null && this.Template == null) {
                return container == null
                    ? this.Selector.SelectTemplate(item)
                    : this.Selector.SelectTemplate(item, container);
            }
            throw new InvalidOperationException("Specify exactly one Template or Selector per case.");
        }
    }
}