# DataTransfer.Core

Библиотека заголовков C++20 для последовательной передачи значений между объектами. В схеме проекта достаточно зависимости `DataTransfer.Core.Native`. Для отдельной компиляции нужны каталоги `Includes/DataTransfer.Core` и `Includes/Reflaction.Core`.

## Описание и выполнение

```cpp
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include <string>

namespace dt = unitoffice::datatransfer::core;

struct Person;

struct PersonDesc : dt::TransferEntityDescBase<PersonDesc, Person> {};

struct Person {
    const PersonDesc& personDesc;
    std::wstring fullName;

    const PersonDesc& GetTransferDesc() const noexcept {
        return this->personDesc;
    }
};

inline constexpr PersonDesc cx_Source{};
inline constexpr PersonDesc cx_Candidate{};
inline constexpr PersonDesc cx_Author{};

inline constexpr auto trans_Import = dt::TransferDesc{
    cx_Source / &Person::fullName >> cx_Candidate / &Person::fullName
};
inline constexpr auto trans_Apply = dt::TransferDesc{
    cx_Candidate / &Person::fullName >> cx_Author / &Person::fullName
};
inline constexpr auto trans_All = trans_Import >> trans_Apply;

int main() {
    const Person source{ cx_Source, L"First" };
    Person candidate{ cx_Candidate, {} };
    Person author{ cx_Author, {} };

    dt::Transfer::st_Execute(trans_All, author, source, candidate);

    dt::Transfer transfer{ trans_All };
    transfer.Bind(cx_Source, source);
    transfer.Bind(cx_Candidate, candidate);
    transfer.Bind(cx_Author, author);
    transfer.Execute();
}
```

Операция `/` строит путь к свойству. Поддерживаются указатели на члены, вложенные пути, `reflaction::core::Path` и именованные поля `reflaction::core::field`. Запись через изменяемую ссылку использует `TransferTraits`. Для записи через сеттер требуется явный способ восстановления.

Записи `TransferDesc{ trans_Import, trans_Apply }` и `trans_Import >> trans_Apply` эквивалентны. Допускается смешивать отдельные правила и вложенные контракты. Каждое правило читает результаты всех предыдущих записей.

## Идентичность и время жизни

- Роль участника определяется адресом исходного описания. Храните описания как `inline constexpr` с префиксом `cx_`. Копия описания получает другой адрес.
- Для автоматического связывания `concepts::TransferEntity` проверяет, что на константном объекте можно вызвать `GetTransferDesc()` и получить lvalue-ссылку на дескриптор с соответствующим `Object_t`. Метод должен возвращать исходную декларацию, поскольку роль определяется по адресу. Порядок участников произвольный. Если два участника вернули одно описание, используйте явное связывание.
- Явный `Bind` задаёт роль объекта независимо от его собственного описания. Он работает и с обычными структурами без `GetTransferDesc()`. Повторный вызов для той же роли заменяет экземпляр.
- Исполнитель хранит копию контракта и заимствует участников. Они должны сохранять свои адреса до завершения всех вызовов `Execute()`. У источника допустим `const`.
- Перед первым чтением проверяются все требуемые роли и доступность получателей для записи. Ошибки привязки вызывают `std::invalid_argument`.

## Подготовка операций

Для одинаковых типов библиотека предлагает `dt::operations::ReplaceOperation`. Подготовка копирует новое значение, а применение и откат выполняют обмен без исключений. Для пары разных типов специализацию задаёт потребитель. Например, в тестах целые числа преобразуются в строки.

```cpp
template<>
struct dt::TransferTraits<int, std::wstring> {
    static auto Prepare(const int& source, std::wstring& target) {
        return dt::operations::ReplaceOperation{ target, std::to_wstring(source) };
    }
};
```

Объявите специализацию до первого правила, использующего эту пару типов. `dt::concepts::Transferable<Source, Target>` проверяет результат `Prepare`. Он должен удовлетворять `dt::concepts::TransferOperation` и предоставлять `void Apply()` и `void Rollback() noexcept`.

## Коллекции и сеттеры

Пример из [тестов](../Tests/DataTransfer.Core/Core.cpp) с именованным свойством Reflaction и явным восстановлением.

```cpp
inline constexpr auto number = refl::field(L"number", &Output::GetNumber, &Output::SetNumber);
inline constexpr auto trans_Values = dt::TransferDesc{
    cx_Input / &Input::number >> cx_Output / &Output::text,
    cx_Input / &Input::items >> dt::append(cx_Output / &Output::history),
    cx_Input / &Input::batches >> cx_Output / &Output::batches,
    cx_Input / &Input::number >> cx_Output / dt::setter(number, &Output::RestoreNumber)
};
```

- Обычная запись заменяет весь вектор. Для разных типов элементов `std::vector` со стандартным аллокатором применяет специализацию пары элементов рекурсивно. Каждый новый элемент получателя создаётся по умолчанию и заполняется во временной коллекции.
- `append` принимает один элемент или вектор того же типа элементов. `dt::operations::AppendOperation` запоминает прежнюю длину и при откате удаляет добавленный хвост. Ёмкость и адреса элементов после перераспределения памяти могут измениться.
- `setter` принимает свойство с геттером и сеттером и функцию восстановления вида `void RestoreNumber(int previous) noexcept`. `dt::operations::SetterOperation` хранит снимок предыдущего значения. Сеттер возвращает `void` либо `bool`, где `false` означает отказ и вызывает исключение. Если `false` в конкретном API означает отсутствие изменений, предоставьте обёртку, которая учитывает это различие. Восстановление должно вернуть всё затронутое состояние даже после частичной записи.
- Для собственного типа можно вернуть `dt::operations::SetterOperation{ target, target.GetValue(), source, &Target::SetValue, &Target::RestoreValue }` прямо из `TransferTraits::Prepare`.

## Откат

Один вызов выполняет все вложенные контракты в общей транзакции. Исполнитель подготавливает каждое правило непосредственно перед его выполнением. `Prepare` оставляет получателя без изменений и сохраняет необходимые значения по значению, поскольку источник может быть временным результатом геттера. Операция попадает в журнал до вызова `Apply`. При исключении исполнитель вызывает `Rollback` в обратном порядке, включая операцию, которая выбросила исключение, и передаёт ошибку вызывающему коду.

Гарантия распространяется на записанные свойства. Геттеры должны обходиться без внешних изменений. Ссылки на изменяемые свойства должны оставаться действительными на протяжении вызова. Операции ввода-вывода, уведомления и одновременное изменение участников другими потоками не входят в транзакцию.

## Тесты

Из Developer PowerShell для VS в корне репозитория:

```powershell
cl /nologo /std:c++20 /EHsc /utf-8 /permissive- /IIncludes\Reflaction.Core /IIncludes\DataTransfer.Core Tests\DataTransfer.Core\Core.cpp /Fo"$env:TEMP\DataTransfer.obj" /Fe"$env:TEMP\DataTransfer.exe"
& "$env:TEMP\DataTransfer.exe"
```