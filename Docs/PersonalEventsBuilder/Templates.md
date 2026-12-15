# Текстовый предпросмотр Word

В разделе прибытия выберите «З лікування» («С лечения») и подтвердите ввод через Enter или выберите кандидата. Панель показывает текст из подтверждённых значений. При переходе в режим без шаблона панель сообщает об этом и отключает обновление.

[Исходный шаблон](../../Sources/Windows/PersonalEventsBuilder/Templates/FromTreatment.xml) копируется при сборке и публикации. Для проверки правок без пересборки измените `Templates\FromTreatment.xml` **рядом с запущенным PersonalEventsBuilder.exe** и нажмите «Обновить шаблон». Чтобы сохранить изменения в репозитории, внесите их в исходный файл.

## Минимальный формат

```xml
<template id="FromTreatment">
    <paragraph>{eventDate}</paragraph>
    <paragraph>{person.rank} {person.fullName}</paragraph>
    <paragraph>Лікувальний заклад: {hospital.name}</paragraph>
</template>
```

- Атрибут `id` совпадает со значением `previewTemplateId` в [каталоге режимов](../../Sources/PersonalEventsBuilder.Core/EventModeCatalog.cpp). Имя файла получается добавлением `.xml`.
- Каждый `paragraph` даёт один абзац. Абзацы разделены переводом строки. Внутри текста `{{` и `}}` обозначают буквальные скобки. Подставленные значения не разбираются повторно.
- Исходный XML ограничен 1 МиБ. DTD запрещены. В тексте используйте стандартное XML-экранирование, например `&amp;`.
- Допустимы только опубликованные строковые поля [схемы предпросмотра](../../Sources/PersonalEventsBuilder.Core/EventWordPreview.p.cpp). Имена чувствительны к регистру.

| Объект | Поля |
| --- | --- |
| Событие | `eventDate` |
| `person` и `report.author` | `fullName`, `rank`, `taxId`, `positionCode`, `positionTitle` |
| `report` | `incomingNumber`, `incomingDate` |
| `hospital` | `name`, `shortName` |
| `primaryDocument` и элементы `documents` | `type`, `number`, `date` |

## Синтаксис текста

Физические переносы строк внутри абзаца и прилегающие отступы удаляются. Для пробела на стыке строк используйте `{#space}`, для перевода строки — `{#newline}`. Маркеры VBA `#_` и `#^` не обрабатываются. Содержимое полей выводится буквально.

```text
{#for doc in documents}
    {#if doc.[type] #and doc.[number]}
        {#newline}{doc.[type]|lowerFirstLetter} № {doc.[number]}
    {#endif}
{#endfor}
```

- `{[person.fullName]}` и `{person.fullName}` читают поле события. В цикле `doc.[type]` относится к элементу, а `[person.fullName]` по-прежнему относится к событию.
- `{#if [path]}…{#else}…{#endif}` проверяет наличие непробельного текста. Ветка `#else` необязательна. Приоритет операций от высшего к низшему — `#not`, `#and`, `#or`. Между операндами и операторами ставьте один пробел.
- Цикл обходит корневую коллекцию в порядке формы. Пустая коллекция ничего не выводит. Вложенные циклы не поддерживаются. Блоки закрываются в том же абзаце.
- Форматтеры после `|` выполняются слева направо. PEB предоставляет `longDate` для дат ДД.ММ.ГГГГ, `lowerFirstLetter` для украинских букв, `reporter` для замены «сам» пустым значением и `initials` для ФИО с фамилией в начале.

«З лікування» соответствует одиночному событию FromHospital. Основной документ идёт перед дополнительными. Для вывода документа нужны тип и хотя бы один реквизит — номер или дата. Падежные формы, история рапортов и сведения о временном исполнении обязанностей в черновике отсутствуют. Используются введённые формы слов. Группировка, `#let`, `#include` и создание DOCX пока не реализованы.

## Выполнение

1. `EventBuilder::BeginPreview` фиксирует черновик и идентификатор шаблона, регистрирует `RenderPreview` в `OperationManager` и отменяет предыдущий запрос. `OperationRunner` выполняет работу в фоне и применяет результат в потоке владельца. При смене режима незавершённый запрос отменяется.
2. [TemplateParser](../../Includes/Templates.Core/UnitOffice/Templates.Core/TemplateParser.h) читает файл через `st_Load` или байты XML через `st_Parse`. Результат содержит абзацы, литералы и пути с позициями в тексте.
3. [TemplateCompiler](../../Includes/Templates.Core/UnitOffice/Templates.Core/TemplateCompiler.h) разрешает пути через Bindings.Core. Ошибки содержат имя источника, строку и позицию. Для неизвестного имени выводятся допустимые поля.
4. `CompiledTemplate::Render` применяет привязки к снимку. PEB повторно использует скомпилированный шаблон до ручного обновления либо смены файла. При ошибке перезагрузки панель показывает диагностику. Исправленный файл можно загрузить той же кнопкой.
5. [WordPreviewModel](../../Sources/Windows/PersonalEventsBuilder/Model/WordPreviewModel.cs) подписывается на `EventBuilder.DraftChanged` независимо от раскладки формы. Ручная правка, подстановка кандидата, добавление документа и смена режима вызывают по одному уведомлению. Изменения неактивного черновика и повторная запись того же значения не запускают предпросмотр.

## Проверка

После сборки Debug x64 запустите из корня UnitOffice в x64 Native Tools Command Prompt.

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\Bindings.Core /I Includes\Templates.Core ^
  /Fo!artifacts\TemplatesTest.obj /Fe!artifacts\TemplatesTest.exe Tests\PersonalEventsBuilder\Templates.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.Templates.Core.Static\Debug\bin\UnitOffice.Templates.Core.Static.lib
!artifacts\TemplatesTest.exe
```

[Интеграционный тест PEB](ExportBindings.md#проверка) дополнительно проверяет чтение файла, смену режима, снимок данных и восстановление после ошибки.