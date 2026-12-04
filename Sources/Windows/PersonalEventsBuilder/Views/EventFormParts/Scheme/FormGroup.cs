using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Markup;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts.Scheme {
    [ContentProperty(Name = nameof(Fields))]
    public class FormGroup : DependencyObject {
        public int Row { get; set; }

        public int Column { get; set; }

        public string LabelKey { get; set; } = "";

        public string AnchorFieldId { get; set; } = "";

        public WinRt.Model.FormGroupId Group { get; set; }

        public Orientation Orientation { get; set; } = Orientation.Horizontal;

        public WinRt.Model.FormPlacement Placement { get; set; }

        public IList<FormField> Fields { get; } = new List<FormField>();
    }
}