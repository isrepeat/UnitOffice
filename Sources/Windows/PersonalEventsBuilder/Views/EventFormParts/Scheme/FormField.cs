using Microsoft.UI.Xaml;

namespace PersonalEventsBuilder.Views.EventFormParts.Scheme {
    public sealed class FormField : DependencyObject {
        public string Field { get; set; } = "";

        public int Width { get; set; } = 1;

        public int Height { get; set; } = 2;

        public string Id { get; set; } = "";
    }
}