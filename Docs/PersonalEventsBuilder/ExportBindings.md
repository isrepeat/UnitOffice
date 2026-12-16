# Bindings.Core

Заголовочная библиотека C++20. [Path](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/Path.h) используется в форме и при подстановке кандидатов. [Schema](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/Schema.h) разрешает именованные пути. Шаблонизатор использует схему для [предпросмотра](Templates.md). Запись документов запланирована отдельно.

```cpp
namespace bind = unitoffice::bindings::core;

constexpr auto name = bind::root<model::EventDraft>() / &model::EventDraft::report / &model::Report::author / &model::Person::fullName;
name.Set(eventDraft, model::DeclinableText{ .nominative = L"Приклад" });
const auto& value = name.Get(eventDraft);
```

Корень пути задаётся на месте через `bind::root<T>()`. Оператор `/` добавляет член текущего объекта. Для формы и схемы составной путь передаётся как параметр шаблона, чтобы значение каждого указателя сохранялось при компиляции.

`Get` сохраняет константность корня и возвращает ссылку на член. `Set` доступен для присваиваемых значений. Уведомлениями модели управляет PEB через `FieldValue`.

## Границы ответственности

Для режима `unitoffice.arrival.from-treatment` два потребителя должны уметь прочитать одно событие. Шаблону нужен текст для приказа, а табличному маппингу нужны значения конкретных типов. Оба получают доступ только к полям, опубликованным в одной схеме PEB.

| Владелец | Решение |
| --- | --- |
| [Форма](FormFields.md) | Подтверждает ввод и поддерживает редактируемый черновик. |
| PEB.Core | Выбирает режим, фиксирует данные, проверяет и обогащает событие. Объявляет публичные имена полей и их связь с моделью. |
| Bindings.Core | Описывает типы и структуру схемы, разрешает путь, проверяет ожидаемый тип и читает значение. Не зависит от PEB, XML и Office. |
| Шаблонизатор | Разбирает подстановки, управляет областью видимости цикла, форматирует значения и указывает место ошибки в файле. |
| Табличный экспортёр | Сопоставляет поля со столбцами, проверяет обязательность, выбирает строки и планирует изменения. |

Существующий [form::bind](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/FormDescription.p.h) описывает доступ к тексту и связанным с ним падежным формам. У экспорта другой жизненный цикл. Скомпилированный путь читает произвольный неизменяемый экземпляр модели и может пережить закрытие формы.

## Схема в PEB.Core

Первую проверку API можно выполнить на копии существующего [EventDraft](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h). Для этого не требуется создавать вторую модель с теми же строками. Ниже `bind` обозначает пространство имён библиотеки привязок.

```cpp
constexpr auto text = bind::object<model::DeclinableText>(
    bind::defaultField<bind::root<model::DeclinableText>() / &model::DeclinableText::nominative>(L"nominative"),
    bind::field(L"genitive", bind::path<&model::DeclinableText::genitive>())
);

constexpr auto person = bind::object<model::Person>(
    bind::field(L"fullName", bind::path<&model::Person::fullName>(), text),
    bind::field(L"rank", bind::path<&model::Person::rank>(), text),
    bind::field(L"positionCode", bind::path<&model::Person::positionCode>())
);

constexpr auto report = bind::object<model::Report>(
    bind::field(L"author", bind::path<&model::Report::author>(), person),
    bind::field(L"incomingNumber", bind::path<&model::Report::incomingNumber>())
);

constexpr auto hospital = bind::object<model::Hospital>(
    bind::field(L"name", bind::path<&model::Hospital::name>(), text),
    bind::field(L"shortName", bind::path<&model::Hospital::shortName>())
);

constexpr auto document = bind::object<model::Document>(
    bind::field(L"type", bind::path<&model::Document::type>()),
    bind::field(L"number", bind::path<&model::Document::number>()),
    bind::field(L"date", bind::path<&model::Document::date>())
);

constexpr auto event = bind::object<model::EventDraft>(
    bind::field<bind::root<model::EventDraft>() / &model::EventDraft::person>(L"person", person),
    bind::field<bind::root<model::EventDraft>() / &model::EventDraft::report>(L"report", report),
    bind::field<bind::root<model::EventDraft>() / &model::EventDraft::hospital>(L"hospital", hospital),
    bind::field<bind::root<model::EventDraft>() / &model::EventDraft::primaryDocument>(L"primaryDocument", document),
    bind::collection<bind::root<model::EventDraft>() / &model::EventDraft::documents>(L"documents", document)
);
```

Схема хранит описания вложенных полей по значению. Имена в этом API задаются строковыми литералами. Тип корня, принадлежность члена классу и совместимость вложенной схемы проверяются при компиляции C++. Пустые и повторяющиеся имена внутри одного объекта отклоняются при создании схемы.

`bind::defaultField` задаёт единственное свойство, которое читается при обращении к объекту как к значению. Путь `hospital.name` разрешается так же, как `hospital.name.nominative`. Явное свойство `hospital.name.genitive` выбирается независимо от значения по умолчанию.

Одна схема `person` используется по двум путям. У путей `person.fullName` и `report.author.fullName` разные цепочки доступа даже при совпадающих ФИО. Поле `taxId` в примере намеренно не опубликовано. Наличие члена в C++ само по себе не даёт доступа к нему через шаблон.

## Разрешение пути и чтение

Потребитель разрешает путь при загрузке правила. При обработке событий он передаёт готовой привязке только данные.

```cpp
auto result = event.Resolve<std::wstring_view>(L"hospital.shortName");
if (const auto* error = std::get_if<bind::BindingError>(&result)) {
    // Вызывающий код добавляет имя файла и позицию подстановки.
    return;
}
const auto& shortName = std::get<0>(result);
const auto first = shortName.Read(firstEvent);
const auto second = shortName.Read(secondEvent);
```

| Операция | Контракт |
| --- | --- |
| `Resolve<T>(path)` | Возвращает `std::variant<Binding<Root, T>, BindingError>`. Проверяет все сегменты и тип конечного значения. |
| `Binding<Root, T>::Read(const Root&)` | Возвращает `T`. Выполняет сохранённую цепочку доступа без разбора пути и поиска имён. |
| `ResolveCollection<TItem>(path)` | Возвращает `std::variant<CollectionBinding<Root, TItem>, BindingError>`. Проверяет тип элемента. |
| `Describe()` | Возвращает дерево опубликованных полей в порядке объявления. |

Поддерживается чтение точного типа значения по копии и `std::wstring_view` для строк `std::wstring`. Привязка владеет цепочкой доступа, не хранит ссылок на исходную схему, строку пути или событие. Строковое представление действительно в течение жизни неизменяемого снимка. Чтение из временного корневого объекта запрещено. План записи, который переживает снимок, копирует нужные значения.

### Коллекции

Для обхода нужны две привязки. Путь к коллекции начинается от события. Путь к номеру документа начинается от элемента. Оба разрешаются один раз, даже если в момент проверки шаблона ещё нет документов.

```cpp
auto documents = event.ResolveCollection<model::Document>(L"documents");
auto number = document.Resolve<std::wstring_view>(L"number");
if (std::holds_alternative<bind::BindingError>(documents) || std::holds_alternative<bind::BindingError>(number)) {
    return;
}
std::vector<std::wstring> numbers;
const bool present = std::get<0>(documents).ForEach(
    eventDraft,
    [&](const model::Document& item) {
        numbers.emplace_back(std::get<0>(number).Read(item));
    }
);
```

[CollectionBinding](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/CollectionBinding.h) поддерживает константные диапазоны с многопроходным обходом и ссылками `const TItem&`, включая `std::deque` и `std::vector`. Обход синхронный, в порядке источника, без копирования элементов. Возвращаемое значение `false` означает отсутствие коллекции или её родителя. Для существующей пустой коллекции результат равен `true`, а обработчик не вызывается.

### Необязательные значения

Если у поля или одного из родителей тип `std::optional`, запросите `Resolve<std::optional<T>>`. При отсутствии любого звена `Read` возвращает `std::nullopt`. Пустая строка и ноль остаются значениями. Для `std::optional<std::wstring>` поддерживается чтение `std::optional<std::wstring_view>`. Чтение обязательного поля как необязательного также допустимо.

Необязательный объект регистрируется через `field` с вложенной схемой его содержимого. В месте перехода через `std::optional` начинается отдельная схема. Оператор `/` предназначен для последовательности прямых членов C++.

### Запись по имени

`Resolve<T>` возвращает привязку с операциями `Read`, `CanWrite` и `TryWrite`. Записывать можно в изменяемое поле совместимого типа. Если родительский объект отсутствует, `TryWrite` возвращает `false`. Для заполнения и очистки необязательного поля используйте `Resolve<std::optional<T>>`. Прямая запись в модель не вызывает уведомлений UI.

### Двусторонняя проекция строки

[RowProjection](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/RowProjection.h) связывает имена верхнего уровня схемы с заголовками таблицы. Каждый путь может вести к вложенному члену модели. Все ячейки строки имеют один тип. Библиотека работает с диапазонами в памяти и не зависит от Excel.

```cpp
constexpr auto draft = bind::root<model::EventDraft>();
constexpr auto columns = bind::object<model::EventDraft>(
    bind::field<draft / &model::EventDraft::hospital / &model::Hospital::shortName>(L"Назва лікарні"),
    bind::field<draft / &model::EventDraft::eventDate>(L"Дата")
);
const std::array<std::wstring_view, 3> headers{ L"Дата", L"Інше", L"Назва лікарні" };
const bind::RowProjection<model::EventDraft, std::wstring> projection{ columns, headers };
std::array<std::wstring, 3> row{ L"01.12.2026", L"Зберегти", L"КМЛ" };
auto eventDraft = projection.ReadRow(row);
eventDraft.eventDate = L"02.12.2026";
projection.WriteRow(eventDraft, row);
```

Конструктор один раз определяет индексы и отклоняет отсутствующие или дублирующиеся обязательные заголовки. `ReadRow` создаёт новый объект, `WriteRow` обновляет только связанные ячейки. Если поле доступно только для чтения, `CanImport()` возвращает `false`, а выгрузка остаётся доступной. В [LookupTable](../../Sources/PersonalEventsBuilder.Core/LookupTable.p.h) первая привязка задаёт колонку поиска независимо от её физической позиции. Список колонок SQL формируется по `schema.Names()`.

### Описание свойств

`Describe()` возвращает собственную копию дерева [FieldInfo](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/FieldInfo.h). У каждого поля есть имя, вид (`Value`, `Object`, `Collection`), `std::type_index`, признак необязательности и дочерние поля. Тип указывается без оболочки `std::optional`, для коллекции указан тип элемента. Признак `isOptional` относится к самому полю. При разрешении полного пути учитывается и отсутствие родителей. Для построения описания экземпляр события не нужен.

### Правила путей

- Сегменты разделены точкой. Регистр значим. Пробелы допускаются внутри имени, но не по краям.
- Путь начинается от корня текущей схемы. Пустой сегмент, индекс, вызов функции или выражение запрещены.
- Вложенный объект раскрывается только через опубликованную схему. Проход через строку или коллекцию как через объект запрещён.
- У `documents` область элемента задаёт потребитель. Для цикла `for document in documents` шаблонизатор разрешает `number` относительно схемы элемента. Имя переменной `document` известно только шаблонизатору.
- В текущей модели `primaryDocument` хранится отдельно, а `documents` содержит только дополнительные документы. Если нужен единый список оснований, его состав и порядок задаёт подготовка события в PEB.

### Диагностика

`BindingError` хранит код, полный путь, имя проблемного сегмента и его индекс с нуля. В `expectedType` хранится запрошенный тип. Если поле найдено, `actualField` содержит его описание. Для `InvalidPath` и `UnknownField` поле `availableNames` перечисляет допустимые имена текущего уровня. Значения события в ошибку не включаются.

| Вход | Результат |
| --- | --- |
| `hospital..name` | `InvalidPath`, сегмент 1 |
| `hospital.shortname` | `UnknownField`, сегмент 1 |
| `person.positionCode.name` | `NotObject`, продолжение после скалярного `positionCode` невозможно |
| `documents.number` | `CollectionScopeRequired`, требуется перейти к схеме элемента |
| `ResolveCollection<model::Document>(L"hospital.name")` | `NotCollection`, найден объект |
| Чтение необязательного поля как обязательного | `OptionalRequired`, нужен `std::optional<T>` |
| `hospital` как строка | `TypeMismatch`, найден объект |

Потребитель добавляет к ошибке имя шаблона, строку и позицию либо идентификатор таблицы и столбца. При обновлении набора правил новые привязки публикуются вместе после успешной проверки всех ссылок. Действующий набор остаётся доступным при ошибке.

## Проверка на двух потребителях

Допустим, снимок содержит полное название «Академічний медичний центр Амстердам» и сокращение «AMC Amsterdam».

| Потребитель | Правило | Результат |
| --- | --- | --- |
| Предпросмотр Word | `Лікарня — {hospital.name} ({hospital.shortName})` | Лікарня — Академічний медичний центр Амстердам (AMC Amsterdam) |
| Табличный профиль | Получить `hospital.shortName` для проверки учреждения | Строка «AMC Amsterdam» |

Это проверка доступа к данным. В реальном шаблоне VBA `FromHospital` для фразы «З …» используется родительный падеж. PEB загружает «Родовий» из справочника и публикует `hospital.name.genitive`. Для Movement профиль прибытия должен определить открытое событие и правила закрытия записи. Библиотека привязок не принимает этих решений.

Для типизированных дат планируется использовать корень `PreparedEvent`. PEB создаёт его из подтверждённого черновика, режима и согласованного снимка справочников. Дату разбирает один раз. Шаблон сможет форматировать `std::chrono::year_month_day`, а таблица получит типизированную дату. Коды должностей остаются строками для сохранения ведущих нулей.

При замене корня PEB пересобирает привязки для новой схемы. Если публичные пути и типы сохранены, файлы правил остаются прежними. Изменение расположения столбцов в Excel затрагивает только источник данных. Замена XML другим форматом затрагивает только разбор правил.

## Проверка

[Тест](../../Tests/PersonalEventsBuilder/Bindings.cpp) использует снимок в памяти. После сборки решения Debug x64 запустите из корня UnitOffice в x64 Native Tools Command Prompt с отключённым отложенным раскрытием переменных.

```cmd
set "UDK_DIAGNOSTIC=%USERPROFILE%\.nuget\packages\universaldevkit.diagnostic\0.1.2\binaries\Dynamic\Debug"
set "PATH=%UDK_DIAGNOSTIC%;%PATH%"
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\Bindings.Core /I Includes\Templates.Core /I Includes\Localization.Core /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /Fo!artifacts\BindingsTest.obj /Fe!artifacts\BindingsTest.exe Tests\PersonalEventsBuilder\Bindings.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Localization.Core.Static\Debug\bin\UnitOffice.Localization.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Templates.Core.Static\Debug\bin\UnitOffice.Templates.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Excel.Core.Static\Debug\bin\UnitOffice.Excel.Core.Static.lib ole32.lib oleaut32.lib uuid.lib ^
  "%UDK_DIAGNOSTIC%\universaldevkit_diagnostic_dynamicd.lib"
!artifacts\BindingsTest.exe
```

Для дополнительной проверки реальных книг передайте `BindingsTest.exe` полный путь к `ШПО.xlsx`. Рядом должна лежать `Установи.xlsx`. Тест выводит количество найденных форм для первых 50 результатов каждого запроса.

Проверка включает [текстовый предпросмотр](Templates.md) на снимке подтверждённого черновика.