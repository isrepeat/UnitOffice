#include <UnitOffice/Reflaction.Core/ICollectionAccessor.h>
#include <UnitOffice/Reflaction.Core/IAccessor.h>
#include <UnitOffice/Reflaction.Core/Schema.h>

#include <type_traits>
#include <stdexcept>
#include <cassert>
#include <utility>
#include <string>
#include <vector>
#include <array>

namespace bind = unitoffice::reflaction::core;

namespace tests {
    struct Person {
        std::wstring name;
        std::wstring rank;
        int age{};
    };

    struct Report {
        Person author;
    };

    struct Draft {
        Person person;
        Report report;
        const Person original{};
    };

    constexpr bind::Path name{ &Person::name };
    constexpr bind::Path rank{ &Person::rank };
    constexpr bind::Path author{ &Draft::report, &Report::author };
    constexpr auto authorName = tests::author / tests::name;
    constexpr auto personName = bind::Path{ &Draft::person } / &Person::name;
    constexpr auto personSchema = bind::object<Person>(
        bind::field(L"name", tests::name),
        bind::field(L"rank", &Person::rank),
        bind::field(L"age", &Person::age)
    );
    constexpr auto schema = bind::object<Draft>(
        bind::field(L"person", &Draft::person, tests::personSchema),
        bind::field(L"author", tests::author, tests::personSchema),
        bind::field(L"original", &Draft::original, tests::personSchema),
        bind::field(L"alias", tests::authorName)
    );

    static_assert(std::is_same_v<decltype(tests::name), decltype(tests::rank)>);
    static_assert(std::is_same_v<decltype(tests::authorName)::Root_t, Draft>);
    static_assert(std::is_same_v<decltype(tests::authorName)::Value_t, std::wstring>);
    static_assert(std::is_same_v<decltype(tests::authorName.Get(std::declval<const Draft&>())), const std::wstring&>);
    constexpr auto relativeName = tests::authorName.RelativeTo(tests::author);
    static_assert(std::is_same_v<decltype(relativeName), decltype(tests::name)>);
    static_assert(tests::schema.Names()[3] == L"alias");

    constexpr bool CheckPath() {
        struct Item {
            int value;
        };
        Item item{};
        constexpr bind::Path path{ &Item::value };
        path.Set(item, 42);
        return path.Get(item) == 42;
    }

    static_assert(tests::CheckPath());

    struct Counter {
        int value{};

        constexpr int GetValue() const {
            return this->value;
        }

        constexpr bool SetValue(int newValue) {
            if (newValue < 0) {
                return false;
            }
            this->value = newValue;
            return true;
        }
    };

    struct OffsetPath {
        using Root_t = Counter;
        using Value_t = int;

        int offset;

        constexpr int Get(const Counter& counter) const {
            return counter.value + this->offset;
        }

        constexpr void Set(Counter& counter, int value) const {
            counter.value = value - this->offset;
        }
    };

    template<class T>
    concept CanEdit = requires(T accessor) { accessor.Set(1); };

    template<class T>
    concept CanReference = requires(T accessor) { accessor.Ref(); };

    constexpr bool CheckAccessor() {
        Counter counter{};
        const bind::Path path{ &Counter::value };
        const bind::Accessor<Counter, decltype(path)> direct{ counter, path };
        direct.Ref() = 3;
        if (bind::Bind(counter, &Counter::value).Get() != 3) {
            return false;
        }
        constexpr bind::Property property{ &Counter::GetValue, &Counter::SetValue };
        constexpr bind::Field named = bind::field(L"value", property);
        static_assert(!CanEdit<decltype(bind::Bind(std::as_const(counter), path))>);
        static_assert(!CanReference<decltype(bind::Bind(counter, named))>);
        static_assert(!CanEdit<decltype(bind::Bind(counter, bind::Property{ &Counter::GetValue }))>);
        return bind::Bind(counter, named).Set(5)
            && !bind::Bind(counter, property).Set(-1)
            && bind::Bind(counter, property).Get() == 5
            && bind::Bind(counter, OffsetPath{ 2 }).Get() == 7;
    }

    static_assert(tests::CheckAccessor());

    void CheckDynamicAccess() {
        constexpr bind::Schema counterSchema = bind::object<Counter>(
            bind::field(L"value", &Counter::value),
            bind::field(L"checked", &Counter::GetValue, &Counter::SetValue),
            bind::field(L"readOnly", &Counter::GetValue),
            bind::field(L"offset", OffsetPath{ 2 })
        );
        using Binding_t = bind::Binding<Counter, int>;
        Counter counter{};
        const Binding_t direct = std::get<Binding_t>(counterSchema.Resolve<int>(L"value"));
        assert(bind::Bind(counter, direct).TryGetMutableRef() == &counter.value);
        const bind::ReadBinding<Counter, int>& read = direct;
        assert(bind::Bind(counter, read).TryGetRef() == &counter.value);
        assert(!bind::Bind(counter, read).CanWrite());

        const Binding_t checked = std::get<Binding_t>(counterSchema.Resolve<int>(L"checked"));
        const bind::Accessor<Counter, Binding_t> accessor = bind::Bind(counter, checked);
        assert(accessor.CanWrite() && !accessor.TryGetMutableRef());
        assert(accessor.Set(7) && !accessor.Set(-1) && accessor.Get() == 7);
        const Binding_t readOnly = std::get<Binding_t>(counterSchema.Resolve<int>(L"readOnly"));
        assert(!bind::Bind(counter, readOnly).CanWrite() && !bind::Bind(counter, readOnly).Set(2));
        const Binding_t offset = std::get<Binding_t>(counterSchema.Resolve<int>(L"offset"));
        assert(!offset.TryGetRef(counter) && !offset.TryGetMutableRef(counter));
        assert(offset.Get(counter) == 9 && offset.Set(counter, 12) && counter.value == 10);
    }

    void CheckBinding() {
        Draft draft{};
        using Text_t = bind::Binding<Draft, std::wstring>;
        const std::array bindings{
            Text_t{ tests::personName },
            Text_t{ tests::authorName }
        };
        assert(bindings[0].Set(draft, L"Person"));
        assert(bindings[1].Set(draft, L"Author"));
        assert(tests::relativeName.Get(draft.report.author) == L"Author");
        assert(tests::authorName.RelativeTo(bind::Path{ &Draft::report }).Get(draft.report) == L"Author");
        struct Pair {
            Person first;
            Person second;
        };
        const auto firstName = bind::Path{ &Pair::first } / tests::name;
        try {
            firstName.RelativeTo(bind::Path{ &Pair::second });
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        assert(tests::author.Get(draft).name == L"Author");
        assert(bindings[0].Get(draft) == L"Person");
        tests::rank.Get(draft.person) = L"Rank";
        assert(tests::name.Get(draft.person) == L"Person");
        assert(tests::rank.Get(draft.person) == L"Rank");
    }

    void CheckSchema() {
        Draft draft{};
        const auto alias = std::get<0>(tests::schema.Resolve<std::wstring>(L"alias"));
        const auto authorBinding = std::get<0>(tests::schema.Resolve<std::wstring>(L"author.name"));
        assert(alias.Set(draft, L"Author") && authorBinding.Get(draft) == L"Author");
        const auto original = std::get<0>(tests::schema.Resolve<std::wstring>(L"original.name"));
        assert(!original.CanWrite() && !original.Set(draft, L"Forbidden"));
        const auto info = tests::schema.Describe();
        assert(info[1].children.front().isWritable && !info[2].children.front().isWritable);

        // Готовая привязка переживает временную схему.
        const auto age = std::get<0>(bind::object<Person>(bind::field(L"years", &Person::age)).Resolve<int>(L"years"));
        assert(age.Set(draft.person, 25) && draft.person.age == 25);
        const auto mismatch = std::get<1>(tests::schema.Resolve<int>(L"author.name"));
        assert(mismatch.code == bind::BindingErrorCode::TypeMismatch && mismatch.segment == 1);
        assert(mismatch.expectedType == typeid(int) && mismatch.actualType == typeid(std::wstring));
        const auto unknown = std::get<1>(tests::schema.Resolve<int>(L"author.missing"));
        assert(unknown.code == bind::BindingErrorCode::UnknownField && unknown.availableNames.size() == 3);
        assert(std::get<1>(tests::schema.Resolve<int>(L"author..age")).code == bind::BindingErrorCode::InvalidPath);
        assert(std::get<1>(tests::schema.Resolve<int>(L"author.age.x")).code == bind::BindingErrorCode::NotObject);
    }
}

namespace segments {
    struct At {
        std::size_t index;
    };

    struct Copy {};

    struct Item {
        int value;
    };

    struct Storage {
        std::array<Item, 2> items;
    };

    namespace concepts {
        template<class TPath>
        concept CanReadValue = requires(TPath path) { path / &Item::value; };
    }
}

template<>
struct bind::PathTraits<std::array<segments::Item, 2>, segments::At> {
    using Value_t = segments::Item;

    static constexpr const Value_t& Get(const std::array<Value_t, 2>& items, segments::At at) {
        return items.at(at.index);
    }

    static constexpr Value_t& Ref(std::array<Value_t, 2>& items, segments::At at) {
        return items.at(at.index);
    }
};

template<>
struct bind::PathTraits<segments::Item, segments::Copy> {
    using Value_t = segments::Item;

    static constexpr Value_t Get(const Value_t& item, segments::Copy) {
        return item;
    }
};

namespace segments {
    constexpr auto item = bind::IdentityPath<std::array<Item, 2>>{} / At{ 1 };
    constexpr auto value = bind::Path{ &Storage::items } / segments::item / &Item::value;
    constexpr auto copy = segments::item / Copy{};
    static_assert(!concepts::CanReadValue<decltype(segments::copy)>);
    static_assert(!bind::concepts::WritablePath<decltype(segments::copy)>);

    constexpr bool CheckPath() {
        Storage storage{};
        segments::value.Set(storage, 42);
        return segments::value.Ref(storage) == 42 && segments::copy.Get(storage.items).value == 42;
    }

    static_assert(segments::CheckPath());

    void CheckBinding() {
        Storage storage{};
        const bind::Binding<Storage, int> writable{ segments::value };
        assert(writable.Set(storage, 12));
        assert(writable.TryGetMutableRef(storage) == &storage.items[1].value);
        const bind::Binding<std::array<Item, 2>, Item> snapshot{ segments::copy };
        assert(snapshot.Get(storage.items).value == 12);
        assert(!snapshot.CanWrite() && !snapshot.TryGetRef(storage.items) && !snapshot.TryGetMutableRef(storage.items));
    }
}

namespace tests {
    void CheckAccessors() {
        Person person{ L"Name", L"Rank" };
        const auto field = bind::Erase(bind::Bind(person, &Person::name));
        assert(field->CanWrite() && field->Set(L"New"));
        assert(&field->Get() == &person.name && person.name == L"New");
        const auto reader = bind::Erase(bind::Bind(std::as_const(person), &Person::name));
        assert(!reader->CanWrite() && !reader->Set(L"Rejected"));

        std::vector<Report> reports;
        const auto reportAuthor = bind::IdentityPath<Report>{} / &Report::author;
        const auto columns = bind::BindCollection(reports, reportAuthor / &Person::name, reportAuthor / &Person::rank);
        const auto table = bind::Erase(columns);
        assert(table->GetRowCount() == 0 && table->GetColumnCount() == 2);
        reports.push_back({ person });
        assert(columns.At<0>(0).Get() == L"New");
        assert(table->CanWrite(0, 1) && table->Set(0, 1, L"Major"));
        reports.resize(64);
        assert(table->GetRowCount() == 64 && table->Get(0, 1) == L"Major");
        assert(&table->Get(0, 1) == &reports.front().author.rank);

        const auto snapshot = bind::Erase(bind::BindCollection(std::as_const(reports), reportAuthor / &Person::rank));
        assert(!snapshot->CanWrite(0, 0) && !snapshot->Set(0, 0, L"Rejected"));
        assert(snapshot->Get(0, 0) == L"Major");
        try {
            table->Get(64, 0);
            assert(false);
        } catch (const std::out_of_range&) {
        }
        try {
            table->Set(0, 2, L"Rejected");
            assert(false);
        } catch (const std::out_of_range&) {
        }
    }
} // namespace tests

int main() {
    tests::CheckAccessors();
    segments::CheckBinding();
    {
        int value = 1;
        auto accessor = bind::Bind(value);
        assert(&accessor.Ref() == &value);
        assert(accessor.Set(7));
        const auto reader = bind::Bind(std::as_const(value));
        assert(&reader.Get() == &value && reader.Get() == 7);
    }
    tests::CheckDynamicAccess();
    tests::CheckBinding();
    tests::CheckSchema();
}