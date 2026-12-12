using System.Collections.Generic;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Controls {
    [ContentProperty(Name = nameof(Cases))]
    public sealed class TypeTemplateSelector : DataTemplateSelector {
        public IList<TemplateCase> Cases { get; } = new List<TemplateCase>();

        protected override DataTemplate SelectTemplateCore(object item) {
            return this.Select(item, null)!;
        }

        protected override DataTemplate SelectTemplateCore(object item, DependencyObject container) {
            return this.Select(item, container)!;
        }

        private DataTemplate? Select(object item, DependencyObject? container) {
            foreach (var templateCase in this.Cases) {
                if (templateCase.Type.IsInstanceOfType(item)) {
                    return templateCase.Select(item, container);
                }
            }
            return null;
        }
    }
}