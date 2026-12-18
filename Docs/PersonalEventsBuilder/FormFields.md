# Форма PersonalEventsBuilder в LastRefact

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/EventModeCatalog.cpp) перечисляет режимы и дополнительные группы полей каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Form/Composition/FormComposition.p.h) задаёт общую строку, кнопки и положение дополнительных групп. `FormFieldLayoutDesc` ссылается на `data::FieldDesc<std::wstring>` и задаёт идентификатор региона, ключ подписи и признак доступности только для чтения. `FormCompositor` сохраняет границы и адрес исходной декларации в `grid::GridRegion<const FormFieldLayoutDesc*>`.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит раскладку каждого посещённого режима до закрытия страницы. При переключении между режимами введённый текст сохраняется. Дополнительный документ получает отдельную группу полей.

Для каждого экземпляра поля `FormBuilder` создаёт [FormField](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormField.h). Он хранит описание разметки и собственное значение `data::Field<std::wstring>`. Метод `GetDesc()` возвращает разметку. Метод `GetData()` открывает доступ к данным. Метод `FormField::GetTransferDesc()` возвращает исходную декларацию из `fields`, которая должна жить дольше поля. Размещение группы доступно через `GetPlacement()`. Сетка и WinRT используют общий `std::shared_ptr<FormField>`. Уведомление WinRT при записи через `IFormField.Value` остаётся ответственностью обёртки. Нативная передача сама по себе не отправляет `PropertyChanged`.

## Декларации обмена

В [тесте формы](../../Tests/PersonalEventsBuilder/FormLayout.cpp) приведён пример с типом `Person`. Роли объявляются как `inline constexpr` в предметных пространствах имён. Их идентичность определяется адресом.

- `data::RecordDesc<Person>` задаёт роль `data::Record<Person>`, содержащего `Person`.
- `data::TableDesc<Person>` привязывается к `data::Table<Person>` с данными `std::vector<Person>`. Операция `tables::candidates >> transfers::operations::SelectRow{ index } >> records::reportAuthor` копирует запись по индексу от нуля. Выход за границы прерывает транзакцию. Обратное добавление выполняет `records::reportAuthor >> dt::append >> tables::candidates`.
- `data::FieldDesc<T>` задаёт роль одного значения. В форме `isReadOnly` запрещает запись из контракта. Передавайте в `st_Execute` сам `FormField`.

Все три типа используют `data::Entity<T>` и `data::EntityDesc<T>`. `GetTransferDesc()` возвращает исходную декларацию, `GetData()` — ссылку на данные. Снимок транзакции содержит только данные.

```cpp
namespace fields {
    inline constexpr data::FieldDesc<int> source{};
    inline constexpr data::FieldDesc<int> target{};
}

namespace transfers {
    inline constexpr auto copy = dt::TransferDesc{
        fields::source >> dt::replace >> fields::target
    };
}

data::Field<int> source{ fields::source, 42 };
data::Field<int> target{ fields::target };
dt::Transfer::st_Execute(transfers::copy, target, source);
```

Для полей формы см. [описание данных и разметки](../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h). В `FormCompositor` передаются декларации из `layouts`, в `TransferDesc` используются декларации из `fields`.

При повторении одной декларации в нескольких группах выбирайте конкретное поле в нужной группе. Для двух экземпляров одной декларации в одном контракте нужны отдельные роли и явный `Bind`. Загрузка книг, выбор строки через UI и предпросмотр пока не подключены.

## Проверка

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core /I Includes\DataTransfer.Core /I Includes\Reflaction.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib
!artifacts\FormLayoutTest.exe
```