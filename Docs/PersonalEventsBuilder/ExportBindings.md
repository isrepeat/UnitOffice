# Bindings.Core

Заголовочная библиотека C++20. [Path](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/Path.h) используется в форме и при подстановке кандидатов. [Schema](../../Includes/Bindings.Core/UnitOffice/Bindings.Core/Schema.h) разрешает именованные пути. Интеграция с XML и запись документов запланированы отдельно.

```cpp
namespace bind = unitoffice::bindings::core;

constexpr auto name = bindings::eventDraft / &model::EventDraft::report / &model::Report::author / &model::Person::fullName;
name.Set(eventDraft, L"Приклад");
const auto& value = name.Get(eventDraft);
```

В [реестре](../../Sources/PersonalEventsBuilder.Core/BindingPaths.p.h) объявлены три корня — `bindings::eventDraft`, `bindings::document` и `bindings::candidateRecord`. Оператор `/` добавляет член текущего объекта. Для формы и схемы составной путь передаётся как параметр шаблона, чтобы значение каждого указателя сохранялось при компиляции.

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

Существующий [form::bind](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/FormDescription.p.h) возвращает изменяемую ссылку на строку черновика либо текущего документа. У экспорта другой жизненный цикл. Скомпилированный путь читает произвольный неизменяемый экземпляр модели и может пережить закрытие формы.

## Схема в PEB.Core

Первую проверку API можно выполнить на копии существующего [EventDraft](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h). Для этого не требуется создавать вторую модель с теми же строками. Ниже `bind` обозначает пространство имён библиотеки привязок.

```cpp
constexpr auto person = bind::object<model::Person>(
    bind::field(L"fullName", bind::path<&model::Person::fullName>()),
    bind::field(L"rank", bind::path<&model::Person::rank>()),
    bind::field(L"positionCode", bind::path<&model::Person::positionCode>())
);

constexpr auto report = bind::object<model::Report>(
    bind::field(L"author", bind::path<&model::Report::author>(), person),
    bind::field(L"incomingNumber", bind::path<&model::Report::incomingNumber>())
);

constexpr auto hospital = bind::object<model::Hospital>(
    bind::field(L"name", bind::path<&model::Hospital::name>()),
    bind::field(L"shortName", bind::path<&model::Hospital::shortName>())
);

constexpr auto document = bind::object<model::Document>(
    bind::field(L"type", bind::path<&model::Document::type>()),
    bind::field(L"number", bind::path<&model::Document::number>()),
    bind::field(L"date", bind::path<&model::Document::date>())
);

constexpr auto event = bind::object<model::EventDraft>(
    bind::field<bindings::eventDraft / &model::EventDraft::person>(L"person", person),
    bind::field<bindings::eventDraft / &model::EventDraft::report>(L"report", report),
    bind::field<bindings::eventDraft / &model::EventDraft::hospital>(L"hospital", hospital),
    bind::field<bindings::eventDraft / &model::EventDraft::primaryDocument>(L"primaryDocument", document)
);
```

Схема хранит описания вложенных полей по значению. Имена в этом API задаются строковыми литералами. Тип корня, принадлежность члена классу и совместимость вложенной схемы проверяются при компиляции C++. Пустые и повторяющиеся имена внутри одного объекта отклоняются при создании схемы.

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
| `ResolveCollection(path)` | Следующий этап. Возвращает описание коллекции со схемой элемента и обходом в исходном порядке. |

Поддерживается чтение точного типа значения по копии и `std::wstring_view` для строк `std::wstring`. Привязка владеет цепочкой доступа, не хранит ссылок на исходную схему, строку пути или событие. Строковое представление действительно в течение жизни неизменяемого снимка. Чтение из временного корневого объекта запрещено. План записи, который переживает снимок, копирует нужные значения.

В первой версии обязательный путь после успешного разрешения всегда читается. Пустая строка допустима. Обязательность заполнения определяет конкретный профиль экспорта. При добавлении необязательных объектов отсутствие значения должно выражаться через `std::optional<T>` и отличаться от ошибки в имени поля.

### Правила путей

- Сегменты разделены точкой. Регистр значим, пробелы автоматически не удаляются.
- Путь начинается от корня текущей схемы. Пустой сегмент, индекс, вызов функции или выражение запрещены.
- Вложенный объект раскрывается только через опубликованную схему. Проход через строку или коллекцию как через объект запрещён.
- После добавления коллекций у `documents` область элемента задаёт потребитель. Для цикла `for document in documents` шаблонизатор разрешает `number` относительно схемы элемента. Имя переменной `document` известно только шаблонизатору.
- В текущей модели `primaryDocument` хранится отдельно, а `documents` содержит только дополнительные документы. Если нужен единый список оснований, его состав и порядок задаёт подготовка события в PEB.

### Диагностика

`BindingError` хранит код, полный путь, номер проблемного сегмента с нуля. Значения события в ошибку не включаются.

| Вход | Результат |
| --- | --- |
| `hospital..name` | `InvalidPath`, сегмент 1 |
| `hospital.shortname` | `UnknownField`, сегмент 1 |
| `person.rank.name` | `NotObject`, продолжение после скалярного `rank` невозможно |
| `documents.number` | `UnknownField`, коллекция пока не опубликована |
| `hospital` как строка | `TypeMismatch`, найден объект |

Потребитель добавляет к ошибке имя шаблона, строку и позицию либо идентификатор таблицы и столбца. При обновлении набора правил новые привязки публикуются вместе после успешной проверки всех ссылок. Действующий набор остаётся доступным при ошибке.

## Проверка на двух потребителях

Допустим, снимок содержит полное название «Академічний медичний центр Амстердам» и сокращение «AMC Amsterdam».

| Потребитель | Правило | Результат |
| --- | --- | --- |
| Предпросмотр Word | `Лікарня — {hospital.name} ({hospital.shortName})` | Лікарня — Академічний медичний центр Амстердам (AMC Amsterdam) |
| Табличный профиль | Получить `hospital.shortName` для проверки учреждения | Строка «AMC Amsterdam» |

Это проверка доступа к данным. В реальном шаблоне VBA `FromHospital` для фразы «З …» используется родительный падеж. Для него PEB должен загрузить «Родовий» из справочника и опубликовать `hospital.genitive`. Для Movement профиль прибытия должен определить открытое событие и правила закрытия записи. Библиотека привязок не принимает этих решений.

Когда потребуются падежи и даты, корнем станет `PreparedEvent`. PEB создаёт его из подтверждённого черновика, режима и согласованного снимка справочников. Дату разбирает один раз. Шаблон сможет форматировать `std::chrono::year_month_day`, а таблица получит типизированную дату. Коды должностей остаются строками для сохранения ведущих нулей.

При замене корня PEB пересобирает привязки для новой схемы. Если публичные пути и типы сохранены, файлы правил остаются прежними. Изменение расположения столбцов в Excel затрагивает только источник данных. Замена XML другим форматом затрагивает только разбор правил.

## Проверка

[Тест](../../Tests/PersonalEventsBuilder/Bindings.cpp) использует снимок в памяти. После сборки решения Debug x64 запустите из корня UnitOffice в x64 Native Tools Command Prompt с отключённым отложенным раскрытием переменных.

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\Bindings.Core /I Includes\PersonalEventsBuilder.Core /I Includes\Excel.Core ^
  /Fo!artifacts\BindingsTest.obj /Fe!artifacts\BindingsTest.exe Tests\PersonalEventsBuilder\Bindings.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib ^
  !artifacts\projects\x64\msbuild\UnitOffice.Excel.Core.Static\Debug\bin\UnitOffice.Excel.Core.Static.lib ole32.lib oleaut32.lib uuid.lib
!artifacts\BindingsTest.exe
```

Следующий этап — обход коллекций и текстовый предпросмотр на снимке подтверждённого черновика.