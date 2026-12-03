using System.Linq;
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

    [ContentProperty(Name = nameof(Fields))]
    public sealed class FormGroupList : FormGroup {
        public string ItemsSource { get; set; } = "";
    }

    public sealed class FormField : DependencyObject {
        public string Field { get; set; } = "";

        public int Width { get; set; } = 1;

        public int Height { get; set; } = 2;

        public string Id { get; set; } = "";
    }

    [ContentProperty(Name = nameof(Groups))]
    public class FormDefinition : DependencyObject {
        public IList<FormGroup> Groups { get; } = new List<FormGroup>();

        internal void ApplyTemplate(WinRt.EventBuilder nt_eventBuilder) {
            var nt_groups = this.Groups.Select(group => new WinRt.Model.FormGroupTemplate {
                Placement = group.Placement,
                Group = group.Group,
                Anchor = group.AnchorFieldId,
                LabelKey = group.LabelKey,
                ItemsSource = group is FormGroupList list ? list.ItemsSource : "",
                Row = group.Row,
                Column = group.Column,
                Vertical = group.Orientation == Orientation.Vertical
            }).ToArray();
            var nt_fields = this.Groups.SelectMany((group, index) => group.Fields.Select(field => new WinRt.Model.FormFieldTemplate {
                GroupIndex = (uint)index,
                Id = field.Id,
                Field = field.Field,
                Width = field.Width,
                Height = field.Height
            })).ToArray();
            nt_eventBuilder.SetFormTemplate(nt_groups, nt_fields);
        }
    }
}