#include <UnitOffice/Reflaction.Core/Schema.h>

#include <type_traits>
#include <cassert>
#include <string>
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

int main() {
    tests::CheckBinding();
    tests::CheckSchema();
}