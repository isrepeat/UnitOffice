# DataTransfer.Core

В правиле `source >> operation >> target` любой участник может быть декларацией целого объекта или путём. `AsTransferPath` дополняет декларацию путём `IdentityPath` и сохраняет её адрес. Временные декларации запрещены. Для `source >> target` используется `replace`. Операция выбирается через `TransferTraits` по типам значений обоих путей и типу операции.

Библиотека заголовков C++20 для последовательной передачи значений между объектами. В схеме проекта достаточно зависимости `DataTransfer.Core.Native`. Для отдельной компиляции нужны каталоги `Includes/DataTransfer.Core` и `Includes/Reflaction.Core`.

## Описание и выполнение

`dt::TransferEntityDesc<T>` объявляет роль участника с данными типа `T`. Две декларации одного типа различаются по адресу. Для обычной структуры используйте `Bind`, а для автоматической привязки возвращайте ссылку на декларацию из `GetTransferDesc()`.

```cpp
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include <string>

namespace dt = unitoffice::datatransfer::core;

struct Person;

using PersonDesc = dt::TransferEntityDesc<Person>;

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

Операция `/` строит путь к свойству. Поддерживаются указатели на члены, вложенные пути, `reflaction::core::Path` и именованные поля `reflaction::core::field`. Операцию выбирает `TransferTraits` по типам исходного значения, операции и целевого значения. Указатель на поле и свойство с сеттером используют один контракт.

Записи `TransferDesc{ trans_Import, trans_Apply }` и `trans_Import >> trans_Apply` эквивалентны. Допускается смешивать отдельные правила и вложенные контракты. Каждое правило читает результаты всех предыдущих записей.

## Идентичность и время жизни

- Роль участника определяется адресом исходного описания. Храните описания как `inline constexpr` с префиксом `cx_`. Копия описания получает другой адрес.
- Для автоматического связывания `concepts::TransferEntity` проверяет, что на константном объекте можно вызвать `GetTransferDesc()` и получить lvalue-ссылку на дескриптор с соответствующим `Object_t`. Метод должен возвращать исходную декларацию, поскольку роль определяется по адресу. Порядок участников произвольный. Если два участника вернули одно описание, используйте явное связывание.
- Обёртка с собственной декларацией может хранить участника внутри. В этом случае `GetData()` возвращает `Object_t&`, а на константной обёртке — `const Object_t&`. Если обёртка предоставляет `bool IsReadOnly() const` и возвращает `true`, разрешено только чтение. Снимок и откат относятся к содержимому. Для объекта, который сам является `Object_t`, приоритет имеет прямое связывание.
- Явный `Bind` задаёт роль объекта независимо от его собственного описания. Он работает и с обычными структурами без `GetTransferDesc()`. Повторный вызов для той же роли заменяет экземпляр.
- Исполнитель хранит копию контракта и заимствует участников. Они должны сохранять свои адреса до завершения всех вызовов `Execute()`. У источника допустим `const`.
- Перед первым чтением проверяются все требуемые роли и доступность получателей для записи. Ошибки привязки вызывают `std::invalid_argument`.

## Операции

```cpp
inline constexpr auto trans_Values = dt::TransferDesc{
    cx_Input / &Input::number >> dt::replace >> cx_Output / number,
    cx_Input / &Input::items >> dt::append >> cx_Output / &Output::history,
    cx_Input / &Input::number >> dt::append >> cx_Output / &Output::history
};
```

- `source >> target` эквивалентно `source >> dt::replace >> target`. Замена вызывает `Accessor::Set`. Для копируемого поля без присваивания используется обмен с копией через `Ref()`. Сеттер, вернувший `false`, прерывает передачу с исключением.
- `dt::append` добавляет элемент или содержимое вектора того же типа в конец вектора через изменяемую ссылку. При добавлении вектора к самому себе сначала копируются исходные элементы.
- Замена векторов с разными типами элементов рекурсивно применяет операцию замены к каждому элементу. Целевой элемент должен поддерживать инициализацию по умолчанию.
- Старые вызовы `dt::append(target)` заменяются на `dt::append >> target`. Вместо `dt::setter(number, restore)` передавайте само свойство `number`.

## Собственная операция

```cpp
struct AddScaled {
    int factor;
};

template<>
struct dt::TransferTraits<int, AddScaled, int> {
    template<class TObject, class TPath>
        requires refl::concepts::ReferenceablePath<TPath, TObject>
    static void Execute(int source, const AddScaled& operation, refl::Accessor<TObject, TPath>& target) {
        target.Ref() += source * operation.factor;
    }
};
```

Здесь `refl` обозначает `unitoffice::reflaction::core`. Специализацию объявляют до первого правила. Например, `cx_Input / &Input::number >> AddScaled{ 2 } >> cx_Output / &Output::number` прибавляет удвоенное число. Операция должна сообщать об ошибке исключением. При работе через `Set` проверяйте возвращённый результат.

## Откат

Перед первой записью в каждый корневой объект транзакция сохраняет один снимок через `TransactionTraits<TObject>::Save`. После успеха всей цепочки снимки освобождаются. При исключении вызывается `Restore(object, snapshot) noexcept` в обратном порядке. Это касается и сеттера, который успел изменить объект до ошибки.

По умолчанию снимок копирует объект целиком и восстанавливается обменом без исключений. Для объектов со ссылками, разделяемыми изменяемыми данными или дорогим копированием задайте специализацию со снимком изменяемых данных. Примеры для `Row` и `Report` есть в [тестах](../Tests/DataTransfer.Core/Core.cpp). Внешние эффекты сеттера автоматически не откатываются. Адреса привязанных участников должны оставаться стабильными на протяжении выполнения.