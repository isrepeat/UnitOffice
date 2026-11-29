using System.Linq;
using System.Collections.Generic;

namespace PersonalEventsBuilder.Views.EventFormParts {
    public sealed class FormColumn {
        public int Start { get; }
        public int Span { get; }
        public int? PrimaryIndex { get; }

        public FormColumn(int start, int span, int? primaryIndex) {
            this.Start = start;
            this.Span = span;
            this.PrimaryIndex = primaryIndex;
        }
    }

    public sealed class EventLayout {
        public UDK.WinUI.Grid.ColumnExtent ColumnExtent { get; }

        public IReadOnlyList<FormColumn> MainColumns { get; }

        public IReadOnlyList<PlacedFormField> Fields { get; }

        internal EventLayout(IReadOnlyList<PlacedFormField> fields, IReadOnlyList<FormColumn> mainColumns) {
            this.Fields = fields;
            this.MainColumns = mainColumns;

            // Центрируем окно по краям основной группы, чтобы подключение расширений не сдвигало основные поля.
            var primary = fields.Where(field => field.Group.Placement == Scheme.FormPlacement.Primary).ToArray();
            double center = (primary.Select(field => field.Bounds.Column).DefaultIfEmpty().Min()
                + primary.Select(field => field.Bounds.Right).DefaultIfEmpty().Max()) / 2.0;

            // Для прокрутки учитываем все поля режима: от первой занятой колонки до правой границы последнего поля.
            // Bounds.Right указывает на колонку сразу за полем. У пустой раскладки обе границы и центр равны нулю.
            this.ColumnExtent = new(fields.Select(field => field.Bounds.Column).DefaultIfEmpty().Min(),
                fields.Select(field => field.Bounds.Right).DefaultIfEmpty().Max(), center);
        }
    }
    public readonly struct PlacedFormField {
        public readonly Scheme.FormField Field;
        public readonly Scheme.FormGroup Group;
        public readonly UDK.WinUI.Grid.GridArea Bounds;

        public PlacedFormField(Scheme.FormGroup formGroup, Scheme.FormField formField, UDK.WinUI.Grid.GridArea gridArea) {
            this.Group = formGroup;
            this.Field = formField;
            this.Bounds = gridArea;
        }
    }
}