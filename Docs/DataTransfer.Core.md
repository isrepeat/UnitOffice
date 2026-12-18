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

Операция `/` строит путь к свойству. Поддерживаются указатели на члены, вложенные пути, `reflaction::core::Path` и именованные поля `reflaction::core::field`. Геттеры доступны для чтения. Для записи нужен путь, возвращающий стабильную изменяемую ссылку. Типы значений должны совпадать. Преобразования и итерация по строкам в этот слой не входят.

Записи `TransferDesc{ trans_Import, trans_Apply }` и `trans_Import >> trans_Apply` эквивалентны. Допускается смешивать отдельные правила и вложенные контракты. Каждое правило читает результаты всех предыдущих записей.

## Идентичность и время жизни

- Роль участника определяется адресом исходного описания. Храните описания как `inline constexpr` с префиксом `cx_`. Копия описания получает другой адрес.
- Для автоматического связывания `concepts::TransferEntity` проверяет, что на константном объекте можно вызвать `GetTransferDesc()` и получить lvalue-ссылку на дескриптор с соответствующим `Object_t`. Метод должен возвращать исходную декларацию, поскольку роль определяется по адресу. Порядок участников произвольный. Если два участника вернули одно описание, используйте явное связывание.
- Явный `Bind` задаёт роль объекта независимо от его собственного описания. Он работает и с обычными структурами без `GetTransferDesc()`. Повторный вызов для той же роли заменяет экземпляр.
- Исполнитель хранит копию контракта и заимствует участников. Они должны сохранять свои адреса до завершения всех вызовов `Execute()`. У источника допустим `const`.
- Перед первым чтением проверяются все требуемые роли и доступность получателей для записи. Ошибки привязки вызывают `std::invalid_argument`.

## Откат

Один вызов выполняет все вложенные контракты в общей транзакции. Для каждой записи исполнитель копирует новое значение в журнал, затем обменивает его со значением получателя. При исключении обратные обмены идут с конца журнала, после чего исключение передаётся вызывающему коду. Значения должны поддерживать копирование и обмен `std::ranges::swap` без исключений при обмене.

Гарантия распространяется на записанные свойства. Геттеры должны обходиться без внешних изменений. Ссылки на изменяемые свойства должны оставаться действительными на протяжении вызова. Операции ввода-вывода, уведомления и одновременное изменение участников другими потоками не входят в транзакцию.

## Тесты

Из Developer PowerShell для VS в корне репозитория:

```powershell
cl /nologo /std:c++20 /EHsc /utf-8 /permissive- /IIncludes\Reflaction.Core /IIncludes\DataTransfer.Core Tests\DataTransfer.Core\Core.cpp /Fo"$env:TEMP\DataTransfer.obj" /Fe"$env:TEMP\DataTransfer.exe"
& "$env:TEMP\DataTransfer.exe"
```