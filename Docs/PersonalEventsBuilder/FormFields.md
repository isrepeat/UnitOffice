# Архитектура формы PersonalEventsBuilder

Для каждого открытого режима Core хранит отдельный черновик события. При переключении режима или пересоздании контролов подтверждённые значения остаются в черновике. Срок хранения ограничен временем жизни модели в памяти. Сохранение события на диск в этот контракт не входит.

## Кто чем управляет

| Компонент | Ответственность |
| --- | --- |
| [EventDraft](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h) | Хранит данные человека, рапорта, больницы, места, даты и продолжительности события, основного и дополнительных документов. |
| [EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) | Выбирает режим, создаёт его `ModeState`, связывает поля с черновиком, добавляет документы и применяет кандидата. |
| [WorkspacePresentation](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.cpp) | Описывает группы, поля, кнопки и геометрию формы. Строит колонки кандидатов по верхнему ряду формы. |
| [FieldBinding и FieldValue](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h) | Первый задаёт способ получить ссылку на член модели. Второй читает и изменяет конкретное значение и уведомляет подписчиков. |
| [FormField в WinRT](../../Sources/Windows/PersonalEventsBuilder.WinRt/FormField.p.h) | Предоставляет описание, значение и уведомления через `IFormField`. |
| [EventForm](../../Sources/Windows/PersonalEventsBuilder/Views/EventForm.xaml) | Выбирает шаблон региона, связывает контрол с полем и следит за уведомлениями. |
| [FormFieldEditor](../../Sources/Windows/PersonalEventsBuilder/Views/EventFormParts/Controls/FormFieldEditor.xaml.cs) | Хранит незавершённый ввод до подтверждения или потери фокуса. |

## От описания поля до значения

В [описании формы](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.cpp) для ФИО задано одно соответствие.

```cpp
constexpr auto name = form::field(
    enums::RegionId::FieldName,
    L"Tr_Field_person_fullName",
    form::bind<&EventDraft::person, &Person::fullName>(
        &CandidateRecord::name,
        L"Tr_CandidateColumnName"
    )
);
```

`FieldName` идентифицирует регион. Пара `&EventDraft::person`, `&Person::fullName` указывает место хранения текста. Указатель `&CandidateRecord::name` задаёт источник для колонки и подстановки. Заголовки формы и колонки локализуются независимо.

При создании режима `ModeState::BindFields` вызывает `FieldBinding.resolve` для каждого описания и получает ссылку на строку. В пределах одного вызова поля, указывающие на одну строку, получают общий `FieldValue`. Нативный `FormFieldDesc` хранит описание привязки и ссылку на этот объект. В WinRT передаются только публичные метаданные и доступ к значению.

```text
WinUI   FormFieldEditor.Text  ── Enter ──►  FormField.Value
                                                ↕ x:Bind TwoWay
WinRT                                      IFormField.Value
                                                ↕
Core                                        FieldValue
                                                ↕
                                      EventDraft.person.fullName
```

Раньше C# передавал идентификатор режима и `RegionKey` в `GetFieldValue` и `SetFieldValue`. Теперь клиент получает готовый объект из `IGridRegion.Data`. Чтение и запись обходятся без поиска в раскладке. Для получения самого объекта по-прежнему нужна созданная привязка. Ключ региона остаётся частью [контракта сетки](GridLayout.md).

## Публичный контракт WinRT

[EventBuilder.idl](../../Sources/Windows/PersonalEventsBuilder.WinRt/IDLs/EventBuilder.idl) определяет операции рабочего пространства.

| Операция | Результат и действия клиента |
| --- | --- |
| `GetModes()`, `SelectedMode`, `SelectMode(id)` | Получить режимы, прочитать или сменить активный режим. Ранее полученные поля остаются связанными со своим черновиком. |
| `GetFormLayout()`, `GetCandidateLayout()` | Получить снимки геометрии и объекты регионов выбранного режима. Значения полей остаются изменяемыми. |
| `AddDocument()` | Добавить документ и получить обновлённую раскладку формы. Заменить снимок формы в кэше текущего режима. |
| `ApplyCandidate(index)` | Применить строку источника с индексом от нуля. Обновления приходят через события полей. Перестраивать раскладку не требуется. |

[Контракт поля](../../Sources/Windows/PersonalEventsBuilder.WinRt/IDLs/IFormField.idl) доступен для регионов формы с данными типа `IFormField`.

```idl
interface IFormField requires Microsoft.UI.Xaml.Data.INotifyPropertyChanged {
    FormFieldDesc FormFieldDesc { get; };
    String Value;
};
```

- [FormFieldDesc](../../Sources/Windows/PersonalEventsBuilder.WinRt/IDLs/FormFieldDesc.idl) содержит `Caption`, `Placement` и `IsReadOnly`. Заголовок проходит через конвертер локализации. Значение отображается как текст.
- `Value` читает подтверждённую строку. Повторная запись той же строки не вызывает событие. Попытку изменить поле с `IsReadOnly = true` Core отклоняет.
- `PropertyChanged` сообщает имя изменившегося свойства `Value`. Клиент читает новое значение из поля. Первое подключение обработчика создаёт подписку на `FieldValue` в Core, удаление последнего освобождает её.

### Редактирование и уведомления

В шаблоне [EventForm.xaml](../../Sources/Windows/PersonalEventsBuilder/Views/EventForm.xaml) свойство `FormField.Value` связано с `IFormField.Value` через `{x:Bind Value, Mode=TwoWay}`. [Контрол поля](../../Sources/Windows/PersonalEventsBuilder/Views/EventFormParts/Controls/FormField.xaml.cs) становится логической целью `Navigator` при навигации и отображает подтверждённое значение через `TextBlock`. При начале ввода поле загружает редактор через `x:Load` и передаёт ему фокус. После потери фокуса редактор выгружается. Он не обращается к `EventBuilder` и не приводит `DataContext` к типу поля.

| Действие | Результат |
| --- | --- |
| F2 или двойной щелчок | Редактор открывается с текущим значением и кареткой в конце текста. |
| Печатный символ при навигации | Редактор открывается с введённым символом вместо прежнего значения. |
| Ввод символов, Alt+Enter в режиме редактирования | Изменяется только текст редактора. Alt+Enter вставляет перенос строки. |
| Enter | Изменённый текст передаётся в `FormField.Value` и через привязку в Core. Системный фокус возвращается в `WorkspaceHost`, поле остаётся выбранным. |
| Esc или потеря фокуса | Временный текст отбрасывается без записи в Core. Esc возвращает фокус в `WorkspaceHost`, при переходе к другому контролу фокус остаётся у него. |
| Изменение из Core | Обновляются отображаемое значение и текст открытого редактора. |

C#/WinRT проецирует обязательный интерфейс поля в `System.ComponentModel.INotifyPropertyChanged`. Для шаблона `EventForm` компилятор `x:Bind` генерирует подписку и отписку при смене источника. Ручные обработчики загрузки поля не требуются.

### Зависимости сборки и выполнения

Core остаётся независимым от WinUI. Для нативной библиотеки [Packages.props](../../Sources/Windows/PersonalEventsBuilder.WinRt/PersonalEventsBuilder.WinRt.Packages.props) подключает пакет WinUI и включает метаданные WebView2, на которые ссылается WinUI. В [описании компонента](../../Projects/Components/Library/PersonalEventsBuilder.WinRt.xml) элемент `Projection/Files.Input` подключает тот же файл к C#-проекции PEB. Для генерации нужен UDK CLI 0.6.6 или новее. Цель `__UniversalDevKitPebWinUIInputs` добавляет `Microsoft.UI.Xaml.winmd` после формирования манифеста собственного компонента. При обновлении Windows App SDK сверяйте версию пакета WinUI с зависимостями приложения.

Проверяйте отправку уведомлений на UI-потоке после инициализации WinUI. Для создания `Microsoft.UI.Xaml.Data.PropertyChangedEventArgs` нужен доступ к классам среды выполнения WinUI. Обычного консольного процесса без инициализации приложения для такого теста недостаточно.

## Подстановка кандидата

[GridTable](../../Sources/Windows/PersonalEventsBuilder/Views/GridTable.xaml.cs) передаёт в команду `SourceIndex` выбранной строки. Заголовок не участвует. Индекс относится к исходному набору кандидатов и действителен, пока этот набор сохраняет порядок. Координата колонки влияет на отображение таблицы, но не определяет, куда записать значение.

В момент привязки полей Core собирает список `CandidateTarget` для доступных для записи полей верхнего ряда. При выборе кандидата `ApplyCandidate` сначала записывает все значения, затем вызывает `Notify()` только для изменившихся полей. Подписчик первого события уже видит обновлённые значения остальных полей.

**Если у поля верхнего ряда отсутствует привязка к члену кандидата, подстановка очищает его.** Например, ФИО берётся из `CandidateRecord.name`, а номер основного документа без источника становится пустым. Дополнительные документы с размещением `Below` сохраняют введённые значения.

## Документы и время жизни

Основной документ хранится в `primaryDocument`, дополнительные — в `documents`. Для каждого используется одно описание типа, номера и даты. Например, `form::bindDocument<&Document::number>()` получает конкретный документ при создании группы. `GroupKey.Occurrence` различает группы в сетке. При последующей записи номера искать документ по позиции не нужно.

Начальные группы `FormExDocument` из режима и команда добавления используют `ModeState::AddDocument()`. Размещение следующей группы под основным документом определяет нативная сетка с политикой `FindFree`. К уже существующим полям привязки заново не создаются.

`FieldValue` использует aliasing-конструктор `std::shared_ptr`. Указатель адресует строку внутри черновика, а совместное владение удерживает весь `EventDraft`. Добавление в конец `std::deque<Document>` сохраняет ссылки на существующие элементы. Удаление, замена и перестановка документов этим контрактом не предусмотрены. Перед реализацией таких операций нужно определить судьбу уже выданных ссылок.

## Как расширять форму

1. Определите владельца значения в `EventDraft`. Если поле показывает уже существующие данные, используйте тот же член модели.
2. В описании формы задайте идентификатор региона, заголовок и [привязку](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/FormDescription.p.h). Для повторяемого документа используйте `bindDocument`. Проверьте поведение при подстановке кандидата.
3. Для нового способа изменения данных обеспечьте уведомления. Прямая запись в строку черновика обходит подписчиков. Для одиночной правки используйте `FormFieldDesc::SetValue`, для групповой операции следуйте порядку `ApplyCandidate`.
4. Проверьте подтверждение и отмену, возврат к режиму, обновление второго представления и сохранение значений после добавления документа. Для обычного текстового поля изменений в `GridCanvas` не требуется.