# UnitOffice

Первый проект в репозитории, **PersonalEventsBuilder**, переносит существующий Excel-проект **PersonalEventBuilder** в настольное приложение для Windows.

Excel-прототип использует книгу с макросами, историю событий и шаблоны для подготовки документов Word. В рабочей копии ExcelPrototype он находится в `PROJECTS_EXCEL/workbook/PersonalEventBuilder/`.

## Документация PersonalEventsBuilder

- [Архитектура формы и контракт IFormField](Docs/PersonalEventsBuilder/FormFields.md) — хранение черновиков, редактирование, подстановка кандидатов и добавление документов.
- [Reflaction.Core](Docs/PersonalEventsBuilder/ExportBindings.md) — типизированные пути формы, кандидатов и именованные привязки.
- [Templates.Core](Docs/PersonalEventsBuilder/Templates.md) — XML-шаблоны и текстовый предпросмотр события.
- [Сквозная сетка](Docs/PersonalEventsBuilder/GridLayout.md) — раскладки, шаблоны регионов, общие оси и кэш визуальных слоёв.