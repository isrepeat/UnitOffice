# Reflaction.Core

`Bind(object)` создаёт `Accessor` с `IdentityPath<TObject>`. `Get()` читает сам объект, `Ref()` возвращает изменяемую ссылку, `Set(value)` присваивает объект целиком. Для константного объекта доступно только чтение.

Экспериментальное ядро доступа к членам объектов C++20. Библиотека состоит из заголовков, зависит только от STL. Для подключения нужен каталог `Includes/Reflaction.Core`.

## Доступ к экземпляру

Подключите `<UnitOffice/Reflaction.Core/Accessor.h>` для работы со статическими путями или `Schema.h` для разрешения имён. Функция `Bind` принимает объект по ссылке и копирует описание пути. Объект должен пережить все обращения через `Accessor`.

```cpp
namespace refl = unitoffice::reflaction::core;

struct Counter {
    int value{};

    int Read() const {
        return this->value;
    }

    bool Write(int newValue) {
        if (newValue < 0) {
            return false;
        }
        this->value = newValue;
        return true;
    }
};

Counter counter{};
using Path_t = refl::Path<int Counter::*>;
refl::Accessor<Counter, Path_t> direct = refl::Bind(counter, &Counter::value);
constexpr refl::Property property{ &Counter::Read, &Counter::Write };
constexpr refl::Field checked = refl::field(L"checked", property);
```

Вызов `direct.Ref() = 5` меняет член напрямую. Вызов `refl::Bind(counter, checked).Set(-1)` возвращает `false` и сохраняет прежнее значение. Для сеттера с результатом `void` успешный вызов `Set` возвращает `true`. Результат `bool` передаётся без изменений.

- `Get()` сохраняет тип результата пути, включая возврат по значению. `Ref()` доступен только для путей, явно предоставляющих изменяемую ссылку. Константный объект доступен только для чтения.
- `Bind` принимает указатель на член, путь, именованный `Field`, `Property`, `Binding` и `ReadBinding`. Для динамических привязок используйте `CanWrite()`, `TryGetRef()` и `TryGetMutableRef()`. Отсутствующая ссылка обозначается `nullptr`.
- Пользовательский путь задаёт `Root_t`, `Value_t`, метод `Get(const Root_t&) const` и при необходимости `Set` и `Ref`. Возможности проверяют `concepts::ReadablePath`, `WritablePath` и `ReferenceablePath`. Ссылки должны указывать на данные объекта. Для вложенной схемы требуется стабильная ссылка на дочерний объект.
- `field(name, getter, setter)` теперь возвращает `Field<Property<...>>`. Имя и метаданные принадлежат `Field`, методы доступа находятся в `field.path`. Для чтения и записи достаточно `Bind(object, field)`.

## Схемы и пути

```cpp
#include <UnitOffice/Reflaction.Core/Schema.h>

namespace bind = unitoffice::reflaction::core;

struct Person {
    std::wstring name;
};

struct Report {
    Person author;
};

constexpr bind::Path name{ &Person::name };
constexpr bind::Path author{ &Report::author };
constexpr auto authorName = author / name;
constexpr auto relativeName = authorName.RelativeTo(author); // Путь от Person к имени.

constexpr auto personSchema = bind::object<Person>(
    bind::field(L"name", name)
);

constexpr auto reportSchema = bind::object<Report>(
    bind::field(L"author", &Report::author, personSchema),
    bind::field(L"authorName", authorName)
);

void Example() {
    Report report{};
    authorName.Set(report, L"Іваненко");

    auto result = reportSchema.Resolve<std::wstring>(L"author.name");
    if (const auto* error = std::get_if<bind::BindingError>(&result)) {
        // Для диагностики доступны error->path, error->segment и error->code.
        return;
    }
    const auto& binding = std::get<0>(result);
    binding.Set(report, L"Петренко");
}
```

- `Path` хранит сегменты по значению. Оператор `/` принимает указатель на член, пользовательский сегмент или готовый путь.
- `Binding<TRoot, TValue>` скрывает длину и типы переходов. Создаётся из пути или через `Resolve`. Готовая привязка хранит путь независимо от схемы. `Get` возвращает значение. `Set` возвращает `false`, если запись недоступна.
- `Schema` задаёт опубликованные имена при компиляции. `Names()` возвращает имена верхнего уровня, `Describe()` описывает дерево. При разрешении пути тип должен совпадать точно. Индекс сегмента ошибки отсчитывается от нуля.

## Чтение, запись и ссылки

`ReadBinding<TRoot, TValue>` открывает только чтение. Его можно получить из обычного `Binding`. Оба типа хранят обработчики по значению. В отличие от статического `Path`, они используют `std::function`, поэтому подготовленную привязку лучше переиспользовать.

`Get` возвращает копию. Для обычных членов `TryGetRef` возвращает указатель на поле конкретного экземпляра, `TryGetMutableRef` требует изменяемого доступа. Указатель действителен, пока существует член и сохраняется его адрес. Вычисляемые свойства не выдают указатели. `CanWrite` сообщает о наличии операции записи, а `Set` проверяет её результат на конкретном объекте.

## Свойства модели

```cpp
constexpr auto nameSchema = bind::object<Name>(
    bind::defaultField(L"nominative", &Name::Text, &Name::SetText),
    bind::field(L"genitive", &Name::Genitive)
);
```

Определение `Name` приведено в [сценариях](../Tests/Reflaction.Core/Scenarios.cpp). Методы чтения и записи именуются по шаблону `SomeFieldName()` и `SetSomeFieldName(value)`. Getter представляет собой константный метод без аргументов, setter принимает значение и возвращает `void` либо `bool`. Getter без setter публикует свойство только для чтения. Правило замены отсутствующего падежа определяет сам `Name`.

Для вложенного объекта сначала проверяется запрошенный тип. Например, `Resolve<Name>(L"person")` возвращает доступ ко всему объекту, а `Resolve<std::wstring>(L"person")` выбирает его единственное свойство по умолчанию. При явном пути `person.genitive` это правило не применяется.

Если поле или один из родителей необязателен, используйте `Resolve<std::optional<T>>`. При отсутствии родителя чтение возвращает `std::nullopt`, запись возвращает `false`. Для существующего родителя можно заполнить или очистить необязательное поле. Обязательное поле нельзя очистить через `nullopt`.

## Обход схемы

`VisitFields(visitor)` передаёт описания всех полей в порядке регистрации. `VisitField(name, visitor)` выбирает одно поле на текущем уровне и сообщает, найдено ли оно. `VisitPath(path, visitor)` обходит вложенность и передаёт в обработчик конечное поле, функцию доступа к его владельцу и индекс сегмента. Отсутствующий владелец даёт нулевой указатель. Визиторы должны компилироваться для всех возможных типов полей. Для выбора нужной категории используйте `if constexpr`.

## Пользовательские сегменты пути

Специализация `PathTraits<TObject, TSegment>` задаёт переход от текущего объекта к следующему значению. Например, для выбора элемента по индексу можно объявить собственный сегмент.

```cpp
struct Row {
    std::size_t index;
};

template<>
struct refl::PathTraits<std::vector<Person>, Row> {
    using Value_t = Person;

    static const Person& Get(const std::vector<Person>& people, Row row) {
        return people.at(row.index);
    }

    static Person& Ref(std::vector<Person>& people, Row row) {
        return people.at(row.index);
    }
};

constexpr auto name = refl::IdentityPath<std::vector<Person>>{} / Row{ 0 } / &Person::name;
```

Для первого сегмента тип задаёт `IdentityPath<T>` или декларация участника передачи. Далее библиотека подставляет тип результата предыдущего сегмента. В `DataTransfer.Core` тот же путь записывается как `people / Row{ 0 } / &Person::name`, где `people` описывает участника с данными `std::vector<Person>`.

- Обязательны `Value_t` и статический `Get(const TObject&, segment)`. Ссылка должна вести к данным объекта. Обычное значение завершает путь.
- Если `Get` возвращает по значению представление данных владельца, например `std::span`, специализация объявляет `static constexpr bool isBorrowedView = true;`. Следующий сегмент может вернуть значение. Для возврата ссылки он дополнительно объявляет `static constexpr bool referencesElement = true;`, гарантируя, что ссылка указывает на элемент владельца и переживёт уничтожение представления. Оба признака относятся только к чтению. Владелец и его буфер должны оставаться действительными.
- Для изменения вложенных данных каждый промежуточный сегмент предоставляет `Ref(TObject&, segment)` с результатом `Value_t&`. Конечный сегмент может реализовать `Set(TObject&, segment, value)` с результатом `void` или `bool`. Значение `false` означает отказ в записи.
- Для проверки префикса в `RelativeTo` его сегменты должны поддерживать сравнение на равенство.

## Доступ без указания типа пути

[IAccessor](../Includes/Reflaction.Core/UnitOffice/Reflaction.Core/IAccessor.h) предоставляет `Get()`, `Set(value)` и `CanWrite()` для одного значения. [ICollectionAccessor](../Includes/Reflaction.Core/UnitOffice/Reflaction.Core/ICollectionAccessor.h) принимает индексы строки и колонки и сообщает размеры коллекции.

```cpp
auto field = refl::Erase(refl::Bind(person, &Person::name));
auto columns = refl::BindCollection(people, &Person::name, &Person::rank);
auto table = refl::Erase(columns);

field->Set(L"Іван");
table->Set(0, 1, L"майор");
```

Для `BindCollection` коллекция должна предоставлять `size()` и `at(row)` со ссылкой на элемент. Типизированный `columns.At<1>(0)` возвращает обычный `Accessor`. Для чтения через интерфейсы пути должны возвращать устойчивую ссылку, а все колонки должны иметь один тип значения. Запись в константный объект возвращает `false`. Неверный индекс приводит к `std::out_of_range`.

`Erase` сохраняет путь и заимствует объект или коллекцию. Владелец должен пережить все обращения через интерфейс. При каждом обращении строка выбирается заново. Ссылку, полученную через `Get`, нельзя сохранять после перемещения элемента.

## Расширения

- [Collections/CollectionBinding.h](../Includes/Reflaction.Core/UnitOffice/Reflaction.Core/Collections/CollectionBinding.h) содержит `collections::collection` и `collections::ResolveCollection<TItem>`. Метод `ForEach` передаёт элементы по константной ссылке. Для отсутствующей коллекции возвращается `false`, для пустой — `true`.
- [Projections/IndexedProjection.h](../Includes/Reflaction.Core/UnitOffice/Reflaction.Core/Projections/IndexedProjection.h) сопоставляет имена верхнего уровня с индексами однородного массива. `Read(values)` создаёт модель, `Write(model, values)` заполняет только объявленные позиции. Свойство только для чтения допускает выгрузку, но запрещает создание модели из массива. Отсутствующие и повторяющиеся обязательные имена отклоняются при создании проекции.

Для каждого расширения подключается собственный заголовок. `Schema.h` не подключает их.

## Проверка

[Тесты](../Tests/Reflaction.Core/Core.cpp) запускаются отдельно от приложений. В x64 Native Tools Command Prompt из корня репозитория выполните

```cmd
if not exist !artifacts\projects\x64\msbuild\Reflaction.Core.Tests mkdir !artifacts\projects\x64\msbuild\Reflaction.Core.Tests
cl /std:c++20 /permissive- /W4 /WX /EHsc /utf-8 /I Includes\Reflaction.Core ^
  /Fo!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.obj ^
  /Fe!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.exe Tests\Reflaction.Core\Core.cpp
!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.exe
cl /std:c++20 /permissive- /W4 /WX /EHsc /utf-8 /I Includes\Reflaction.Core ^
  /Fo!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Scenarios.obj /Fe!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Scenarios.exe Tests\Reflaction.Core\Scenarios.cpp
!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Scenarios.exe
```