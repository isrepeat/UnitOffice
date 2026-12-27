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

- Атрибут `id` совпадает со значением `previewTemplateId` в [каталоге режимов](../../Sources/PersonalEventsBuilder.Core/Modes/EventModeCatalog.cpp). Имя файла получается добавлением `.xml`.
- Каждый `paragraph` даёт один абзац. Абзацы разделены переводом строки. Внутри текста `{{` и `}}` обозначают буквальные скобки. Подставленные значения не разбираются повторно.
- Исходный XML ограничен 1 МиБ. DTD запрещены. В тексте используйте стандартное XML-экранирование, например `&amp;`.
- Допустимы только опубликованные строковые поля [схемы предпросмотра](../../Sources/PersonalEventsBuilder.Core/Definitions/Templates/EventSchema.p.h). Имена чувствительны к регистру.

| Объект | Поля |
| --- | --- |
| Событие | `eventDate` |
| `person` и `report.author` | `fullName`, `rank`, `taxId`, `positionCode`, `positionTitle` |
| `report` | `incomingNumber`, `incomingDate` |
| `hospital` | `name`, `shortName` |
| `primaryDocument` и элементы `documents` | `type`, `number`, `date` |

## Падежи из справочников

У `hospital.name`, а также у `fullName`, `rank` и `positionTitle` объекта `person` или `report.author` есть свойства `nominative`, `genitive`, `dative`, `accusative`, `instrumental`, `locative`, `vocative`. Короткий путь `{[hospital.name]}` равнозначен `{[hospital.name.nominative]}`.

```text
З {[hospital.name.genitive]|lowerFirstLetter}
{[person.rank.genitive]} {[person.fullName.accusative]}
{[report.author.fullName.genitive]|initials}
```

ШПО предоставляет родительный, дательный и винительный падежи. В «Установи.xlsx» для полного названия есть родительный и винительный. Если запрошенной формы нет, предпросмотр возвращает именительный падеж для введённого значения. Пустое исходное поле остаётся пустым. Автоматического склонения нет.

[Конфигурация](../../Sources/PersonalEventsBuilder.Core/Configuration/Configuration.p.cpp) задаёт пути к книгам, физические имена листов, диапазоны и заголовки колонок. В [Definitions](../../Sources/PersonalEventsBuilder.Core/Definitions) описаны ключи, запросы и схемы переноса для `Names`, `Ranks`, `Positions` и `Hospitals`. Общие правила находятся в [Declension.p.h](../../Sources/PersonalEventsBuilder.Core/Definitions/Declension.p.h).

[Declensions](../../Sources/PersonalEventsBuilder.Core/Data/Declensions.p.h) индексирует формы по ключам. ФИО связывается с записью ШПО по РНОКПП, должность по коду. Звание и больница используют само название. При неоднозначном соответствии или ручном изменении исходного текста подстановка чужих падежных форм исключается. Перестановка колонок не меняет результат переноса.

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
- Форматтеры после `|` выполняются слева направо. PEB предоставляет `initials` для ФИО с фамилией в начале. Операции с языком документа описаны ниже.

«З лікування» соответствует одиночному событию FromHospital. Основной документ идёт перед дополнительными. Для вывода документа нужны тип и хотя бы один реквизит — номер или дата. Падежные формы, история рапортов и сведения о временном исполнении обязанностей в черновике отсутствуют. Используются введённые формы слов. Группировка и создание DOCX пока не реализованы.

## Локальные переменные и фрагменты

```text
{#let author = [report.author.fullName]|initials}
{#if [$author]}Рапорт {[$author]}{#endif}
{#include Common::Document([primaryDocument])}
{#for item in documents}
    {#include Common::Document([item])}
{#endfor}
```

`#let` сохраняет строковый результат выражения, включая цепочку форматтеров. Выражение выполняется один раз при каждом проходе через объявление. Обращение `[$author]` можно использовать в условиях, выводе и цепочках форматтеров. Имя начинается с латинской буквы или подчёркивания, далее допустимы и цифры. Повторное объявление видимого имени запрещено. На верхнем уровне имя доступно до конца шаблона, включая следующие абзацы. Внутри ветви или итерации оно доступно только до её конца.

`#include` вставляет текст фрагмента в месте вызова. Аргумент в квадратных скобках задаёт объект, относительно которого читаются поля. Например, в [Common.Document.xml](../../Sources/Windows/PersonalEventsBuilder/Templates/Common.Document.xml) выражение `[type]` читает тип переданного документа. Если необязательный объект отсутствует, фрагмент пропускается. Без аргумента (`{#include Common::Document}` или `{#include Common::Document()}`) используется текущий элемент цикла либо корень шаблона. Фрагмент имеет собственные локальные переменные и использует локаль вызывающего документа.

В PEB каждый сегмент идентификатора подчиняется правилам имени переменной. Разделитель `::` соответствует точке в имени файла рядом с основным шаблоном. Атрибут `id` должен точно совпадать с идентификатором вызова. Вложенные подключения разрешены, циклы запрещены. Компилятор проверяет все ветви и читает каждый подключённый файл один раз за компиляцию. «Обновить шаблон» перечитывает всю цепочку.

## Локализация документа

Имена булевых функций DSL начинаются с `is`, соответствующих методов C++ — с `Is`.

Аргументы форматтера указываются в круглых скобках. Если обязательных аргументов нет, скобки можно опустить. Например, `|initials` и `|initials()` равнозначны. При вызове без аргументов применяются значения по умолчанию, если они предусмотрены форматтером. Для `format`, `lookup` и `isEqualIgnoreCase` нужен один ресурс.

В динамических ключах DSL, C++ и C# разделяйте части через `::`. В записи `Підстава: {@Tr_Self}` одиночное двоеточие вне скобок попадёт в документ как обычный знак препинания.

Атрибут `culture` задаёт язык документа независимо от языка интерфейса. В [украинской](../../Sources/Windows/PersonalEventsBuilder/Localization/Strings/uk-UA/Documents.xml) и [русской](../../Sources/Windows/PersonalEventsBuilder/Localization/Strings/ru-RU/Documents.xml) картах ключи совпадают. Текст, написанный непосредственно в XML, остаётся на исходном языке. Шаблоны без ресурсов могут не указывать локаль.

```xml
<template id="Example" culture="uk-UA">
    <paragraph>Підстава: рапорт</paragraph>
    <paragraph>{[eventDate]|format(@Tr_Date::Official)}</paragraph>
    <paragraph>{#if [report.author.fullName]|isEqualIgnoreCase(@Tr_Self)}{[person.fullName]}{#endif}</paragraph>
</template>
```

| Выражение | Результат |
| --- | --- |
| `{@Tr_Date::Official}` | Строка из ключа `Tr_Date_Official` |
| `{[eventDate]\|format(@Tr_Date::Official)}` | Дата ДД.ММ.ГГГГ по маске Windows из `Tr_Date_Official`. Незавершённая или ошибочная дата остаётся без изменений |
| `{[hospital.name]\|lowerFirstLetter}` | Первая буква в нижнем регистре с учётом локали |
| `{[report.author.fullName]\|isEqualIgnoreCase(@Tr_Self)}` | Строка `1` при совпадении без учёта регистра и крайних пробелов, иначе пусто |
| `{[primaryDocument.type]\|lookup(@Tr_Document)}` | Для кода `Extract` читает `Tr_Document_Extract`. Сначала добавьте такой ключ в карту. Пустое поле даёт пустую строку |

### Генерация ресурсов

Редактируйте `Resources.xml` для интерфейса и `Documents.xml` для шаблонов в `Sources/Windows/PersonalEventsBuilder/Localization/Strings/<culture>`. Обычная строка задаётся через `<string id="Tr_Self">сам</string>`. Для `noun` ключ образуют идентификатор, падеж и число. Именительный падеж и единственное число опускаются. Для `format` имя варианта становится суффиксом ключа, например `official` даёт `_Official`.

При сборке [GenerateResources.ps1](../../Sources/Windows/PersonalEventsBuilder/Localization/GenerateResources.ps1) объединяет все XML одной локали в одну карту `Resources.resw` в промежуточном каталоге проекта. Генератор отклоняет повторяющиеся ключи, включая совпадения между файлами, и проверяет совпадение наборов ключей между языками. Для нового языка добавьте каталог с ресурсами и обновите проекты.

WinUI и предпросмотр используют карту `Resources` в `PersonalEventsBuilder.pri`. [UiStrings](../../Sources/Windows/PersonalEventsBuilder/Localization/UiStrings.cs) оставляет для интерфейса системный контекст MRT, а для документа задаёт `Language` в отдельном контексте. Через делегат WinRT `ResourceLookupFn` библиотека `Localization.Core` запрашивает строку по языку и ключу. При отсутствии ключа шаблонизатор сообщает об ошибке. Базовая форма автоматически не подставляется.

После изменения ресурсов пересоберите и перезапустите приложение. Кнопка обновления перечитывает только XML шаблона. Тесты Templates и FormLayout используют тестовый поставщик строк без PRI.

В [Localization.Core](../../Includes/Localization.Core/UnitOffice/Localization.Core/Localization.h) один ключ можно получить из статических частей или динамической строки.

```cpp
namespace loc = unitoffice::localization::core;
constexpr loc::ResourceKey date{ L"Tr_Date" };
constexpr loc::ResourceKey official{ L"Official" };
const loc::Localization localization{ L"uk-UA", resourceProviderFn };
const auto text = localization.Get(date / official);
const auto translation = localization.Find(L"Tr_Date::Official");
```

Порядок модификаторов значим. Составной ключ формируется при компиляции, наличие перевода проверяется при чтении. Для внешнего источника можно передать готовый словарь в конструктор `Localization`. Системные названия месяцев и регистр обрабатывает Windows. Формы предметных слов задаёт автор карты.

## Выполнение

1. `EventBuilder::BeginPreview` получает снимок `Workspace::GetFormValues()` в потоке владельца. [FromTreatmentBuilder](../../Sources/PersonalEventsBuilder.Core/Events/FromTreatmentBuilder.p.cpp) читает из него данные события через схемы `Personnel` и `Event`, затем применяет доступные склонения. Для основного и дополнительных документов используется одна схема. Ключ экземпляра группы различает одноимённые поля, порядок групп определяет порядок документов. [Схема события](../../Sources/PersonalEventsBuilder.Core/Definitions/Events/FromTreatment.p.h) переносит данные в независимый `RenderContext`. После регистрации операции `RenderPreview` механизм `OperationRunner` запускает рендер в фоне и возвращает результат в поток владельца.
2. [TemplateParser](../../Includes/Templates.Core/UnitOffice/Templates.Core/TemplateParser.h) читает файл через `st_Load` или байты XML через `st_Parse`. Результат содержит абзацы, литералы и пути с позициями в тексте.
3. [TemplateCompiler](../../Includes/Templates.Core/UnitOffice/Templates.Core/TemplateCompiler.h) разрешает пути через Reflaction.Core. Ошибки содержат имя источника, строку и позицию. Для неизвестного имени выводятся допустимые поля.
4. `CompiledTemplate::Render` применяет привязки к снимку. PEB повторно использует скомпилированный шаблон до ручного обновления либо смены файла. При ошибке перезагрузки панель показывает диагностику. Исправленный файл можно загрузить той же кнопкой.
5. [WordPreviewModel](../../Sources/Windows/PersonalEventsBuilder/Model/WordPreviewModel.cs) отменяет предыдущий запрос и проверяет номер версии при получении текста. Превью обновляется при подтверждении поля, выборе кандидата, добавлении документа, обновлении источников и смене режима.

## Проверка

После сборки Debug x64 запустите из корня UnitOffice в x64 Native Tools Command Prompt.

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\Reflaction.Core /I Includes\Templates.Core /I Includes\Localization.Core ^
  /Fo!artifacts\TemplatesTest.obj /Fe!artifacts\TemplatesTest.exe Tests\PersonalEventsBuilder\Templates.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.Localization.Core.Static\Debug\bin\UnitOffice.Localization.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Templates.Core.Static\Debug\bin\UnitOffice.Templates.Core.Static.lib
!artifacts\TemplatesTest.exe
```

[Интеграционный тест формы](FormFields.md#проверка) проверяет реальный шаблон, смену режима, независимость снимка от дальнейшего редактирования формы, порядок документов и перезагрузку шаблона.