# Reflaction.Core

Экспериментальное ядро доступа к членам объектов C++20. Библиотека состоит из заголовков, зависит только от STL. Для подключения нужен каталог `Includes/Reflaction.Core`.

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

- `Path` хранит указатели на члены по значению. `Get` возвращает ссылку с учётом константности объекта. Оператор `/` принимает следующий указатель или готовый путь.
- `Binding<TRoot, TValue>` скрывает длину и типы переходов. Создаётся из пути или через `Resolve`. Готовая привязка хранит путь независимо от схемы. `Get` возвращает значение. `Set` возвращает `false`, если запись недоступна.
- `Schema` задаёт опубликованные имена при компиляции. `Names()` возвращает имена верхнего уровня, `Describe()` описывает дерево. При разрешении пути тип должен совпадать точно. Индекс сегмента ошибки отсчитывается от нуля.

В первой версии поддерживаются обычные копируемые значения и вложенные объекты. Коллекции, необязательные значения, свойства по умолчанию и проекции не имеют специальной обработки.

[Тесты](../Tests/Reflaction.Core/Core.cpp) запускаются отдельно от приложений. В x64 Native Tools Command Prompt из корня репозитория выполните

```cmd
if not exist !artifacts\projects\x64\msbuild\Reflaction.Core.Tests mkdir !artifacts\projects\x64\msbuild\Reflaction.Core.Tests
cl /std:c++20 /permissive- /W4 /WX /EHsc /utf-8 /I Includes\Reflaction.Core ^
  /Fo!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.obj ^
  /Fe!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.exe Tests\Reflaction.Core\Core.cpp
!artifacts\projects\x64\msbuild\Reflaction.Core.Tests\Core.exe
```