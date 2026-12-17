# UnitOffice

Первый проект в репозитории, **PersonalEventsBuilder**, переносит существующий Excel-проект **PersonalEventBuilder** в настольное приложение для Windows.

Excel-прототип использует книгу с макросами, историю событий и шаблоны для подготовки документов Word. В рабочей копии ExcelPrototype он находится в `PROJECTS_EXCEL/workbook/PersonalEventBuilder/`.

## Документация PersonalEventsBuilder

В ветке `LastRefact` доступны выбор режима, ручной ввод и добавление документов. Справочники, поиск кандидатов и предпросмотр отключены. Предыдущая интеграция сохранена в коммите `ba60230`.

- [Поля и режимы формы](Docs/PersonalEventsBuilder/FormFields.md)
- [Reflaction.Core](Docs/PersonalEventsBuilder/ExportBindings.md) и [Templates.Core](Docs/PersonalEventsBuilder/Templates.md) — примеры интеграции до рефакторинга.
- [Сквозная сетка](Docs/PersonalEventsBuilder/GridLayout.md) — раскладки, шаблоны регионов, общие оси и кэш визуальных слоёв.