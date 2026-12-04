using System.Collections.Generic;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Views.EventFormParts {
    internal static class FormTemplateMapper {
        // Преобразует XAML-схему в два массива шаблонов для передачи через WinRT.
        internal static (WinRt.Model.FormGroupTemplate[] Groups, WinRt.Model.FormFieldTemplate[] Fields) Map(Scheme.FormScheme formScheme) {
            var nt_groups = new WinRt.Model.FormGroupTemplate[formScheme.Groups.Count];
            var nt_fields = new List<WinRt.Model.FormFieldTemplate>();
            for (int index = 0; index < nt_groups.Length; index++) {
                var formGroup = formScheme.Groups[index];
                // Сохраняет порядок групп. Источник повторений задаётся только у FormGroupList.
                nt_groups[index] = new WinRt.Model.FormGroupTemplate {
                    Placement = formGroup.Placement,
                    Group = formGroup.Group,
                    Anchor = formGroup.AnchorFieldId,
                    LabelKey = formGroup.LabelKey,
                    ItemsSource = formGroup is Scheme.FormGroupList formGroupList ? formGroupList.ItemsSource : "",
                    Row = formGroup.Row,
                    Column = formGroup.Column,
                    Vertical = formGroup.Orientation == Orientation.Vertical
                };

                // Поля идут в общем массиве. GroupIndex указывает на их группу в массиве групп.
                foreach (var formField in formGroup.Fields) {
                    nt_fields.Add(new WinRt.Model.FormFieldTemplate {
                        GroupIndex = (uint)index,
                        Id = formField.Id,
                        Field = formField.Field,
                        Width = formField.Width,
                        Height = formField.Height
                    });
                }
            }
            return (nt_groups, nt_fields.ToArray());
        }
    }
}