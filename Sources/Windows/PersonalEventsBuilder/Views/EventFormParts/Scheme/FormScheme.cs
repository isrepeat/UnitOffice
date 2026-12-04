using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Markup;

namespace PersonalEventsBuilder.Views.EventFormParts.Scheme {
    [ContentProperty(Name = nameof(Groups))]
    public class FormScheme : DependencyObject {
        public IList<FormGroup> Groups { get; } = new List<FormGroup>();
    }
}