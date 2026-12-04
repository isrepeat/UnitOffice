using Microsoft.UI.Xaml.Markup;

namespace PersonalEventsBuilder.Views.EventFormParts.Scheme {
    [ContentProperty(Name = nameof(Fields))]
    public sealed class FormGroupList : FormGroup {
        public string ItemsSource { get; set; } = "";
    }
}