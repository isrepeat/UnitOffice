#include <UnitOffice/Reflaction.Core/Collections/CollectionBinding.h>
#include <UnitOffice/Reflaction.Core/Projections/IndexedProjection.h>

#include <cassert>
#include <array>
#include <deque>

namespace refl = unitoffice::reflaction::core;

namespace tests {
    struct Name {
        std::wstring nominative;
        std::wstring genitive;

        const std::wstring& Genitive() const noexcept {
            return this->genitive.empty() ? this->nominative : this->genitive;
        }

        const std::wstring& Text() const {
            return this->nominative;
        }

        bool SetText(const std::wstring& value) {
            if (value.empty()) {
                return false;
            }
            if (value != this->nominative) {
                this->nominative = value;
                this->genitive.clear();
            }
            return true;
        }
    };

    struct Document {
        std::wstring number;
    };

    struct Report {
        Name author;
        std::optional<std::wstring> number;
        std::optional<std::deque<Document>> documents;
    };

    struct Draft {
        Name person;
        std::optional<Report> report;
        Document primary;
        std::deque<Document> documents;
    };

    constexpr auto nameSchema = refl::object<Name>(
        refl::defaultField(L"nominative", &Name::Text, &Name::SetText),
        refl::field(L"genitive", &Name::Genitive)
    );
    constexpr auto documentSchema = refl::object<Document>(
        refl::field(L"number", &Document::number)
    );
    constexpr auto reportSchema = refl::object<Report>(
        refl::field(L"author", &Report::author, tests::nameSchema),
        refl::field(L"number", &Report::number),
        refl::collections::collection(L"documents", &Report::documents, tests::documentSchema)
    );
    constexpr auto schema = refl::object<Draft>(
        refl::field(L"person", &Draft::person, tests::nameSchema),
        refl::field(L"report", &Draft::report, tests::reportSchema),
        refl::field(L"primary", &Draft::primary, tests::documentSchema),
        refl::collections::collection(L"documents", &Draft::documents, tests::documentSchema)
    );

    void CheckForm() {
        Draft draft{};
        const auto person = std::get<0>(tests::schema.Resolve<Name>(L"person"));
        const auto text = std::get<0>(tests::schema.Resolve<std::wstring>(L"person"));
        const auto genitive = std::get<0>(tests::schema.Resolve<std::wstring>(L"person.genitive"));
        assert(person.TryGetMutableRef(draft) == &draft.person);
        const refl::ReadBinding<Draft, Name> readOnly = person;
        assert(readOnly.TryGetRef(draft) == &draft.person);

        // Подстановка переносит обе формы, ручная правка проходит через setter.
        assert(person.Set(draft, Name{ L"Іваненко", L"Іваненка" }));
        assert(text.Get(draft) == L"Іваненко" && genitive.Get(draft) == L"Іваненка");
        assert(!genitive.CanWrite() && !genitive.Set(draft, L"Other"));
        assert(text.CanWrite() && !text.TryGetMutableRef(draft) && !genitive.TryGetRef(draft));
        assert(!text.Set(draft, L"") && !draft.person.genitive.empty());
        assert(text.Set(draft, L"Петренко") && draft.person.genitive.empty());
        assert(genitive.Get(draft) == L"Петренко");
        const auto info = tests::schema.Describe();
        assert(info[0].children.front().isDefault && !info[0].children.back().isWritable);
        assert(info[1].isOptional && info.back().isCollection);
    }

    void CheckDocuments() {
        Draft draft{};
        const auto number = std::get<0>(tests::documentSchema.Resolve<std::wstring>(L"number"));
        const auto primary = std::get<0>(tests::schema.Resolve<std::wstring>(L"primary.number"));
        assert(primary.TryGetMutableRef(draft) == &draft.primary.number);
        assert(number.Set(draft.primary, L"01") && primary.Get(draft) == L"01");
        assert(number.Set(draft.documents.emplace_back(), L"02"));
        assert(number.Set(draft.documents.emplace_back(), L"03"));

        // Компилятор шаблона получает тип элемента и схему через публичный обход.
        std::wstring output;
        const bool found = tests::schema.VisitField(L"documents", [&]<class TField>(const TField& field) {
            if constexpr (TField::collection) {
                using Item_t = typename decltype(field.schema)::Root_t;
                const auto items = std::get<0>(refl::collections::ResolveCollection<Item_t>(tests::schema, field.name));
                const auto itemNumber = std::get<0>(field.schema.template Resolve<std::wstring>(L"number"));
                assert(items.ForEach(draft, [&](const Item_t& item) { output += itemNumber.Get(item); }));
            }
        });
        assert(found && output == L"0203");

        // Подключаемый фрагмент получает документ в качестве собственного корня.
        std::wstring fragment;
        auto render = [&]<class TField>([[maybe_unused]] const TField& field, [[maybe_unused]] const auto& parent, std::size_t) {
            if constexpr (TField::nested) {
                const auto* owner = parent(draft);
                if (owner) {
                    if constexpr (std::is_same_v<typename TField::Value_t, Document>) {
                        const auto& child = field.path.Get(*owner);
                        const auto resolved = field.schema.template Resolve<std::wstring>(L"number");
                        fragment = std::get<0>(resolved).Get(child);
                    }
                }
            }
        };
        const auto error = tests::schema.VisitPath(L"primary", render);
        assert(!error && fragment == L"01");
        assert(!tests::schema.VisitField(L"unknown", [](const auto&) {}));
        assert(std::get<1>(tests::schema.Resolve<std::wstring>(L"documents.number")).code == refl::BindingErrorCode::CollectionScopeRequired);
        assert(std::get<1>(refl::collections::ResolveCollection<Name>(tests::schema, L"documents")).code == refl::BindingErrorCode::TypeMismatch);
        assert(std::get<1>(refl::collections::ResolveCollection<Name>(tests::schema, L"person")).code == refl::BindingErrorCode::NotCollection);
    }

    void CheckOptional() {
        using Text_t = std::optional<std::wstring>;
        Draft draft{};
        const auto author = std::get<0>(tests::schema.Resolve<Text_t>(L"report.author"));
        const auto number = std::get<0>(tests::schema.Resolve<Text_t>(L"report.number"));
        const auto items = std::get<0>(refl::collections::ResolveCollection<Document>(tests::schema, L"report.documents"));
        const auto visit = [](const Document&) {};
        assert(!author.Get(draft) && !author.Set(draft, L"Missing") && !draft.report);
        assert(!number.TryGetRef(draft) && !items.ForEach(draft, visit));
        assert(std::get<1>(tests::schema.Resolve<std::wstring>(L"report.number")).code == refl::BindingErrorCode::OptionalRequired);
        draft.report.emplace();
        assert(author.Set(draft, L"Author") && author.Get(draft) == L"Author");
        assert(!author.Set(draft, std::nullopt));
        assert(number.Set(draft, L"123") && number.Get(draft) == L"123");
        assert(number.Set(draft, std::nullopt) && !draft.report->number);
        assert(!items.ForEach(draft, visit));
        draft.report->documents.emplace();
        assert(items.ForEach(draft, visit));
    }

    void CheckProjection() {
        constexpr auto columns = refl::object<Name>(
            refl::field(L"Повна назва", &Name::nominative),
            refl::field(L"Родовий", &Name::genitive)
        );
        using Projection_t = refl::projections::IndexedProjection<Name, std::wstring>;
        const std::array<std::wstring_view, 3> names{ L"Родовий", L"Код", L"Повна назва" };
        const Projection_t projection{ columns, names };
        std::array<std::wstring, 3> values{ L"Лікарні", L"001", L"Лікарня" };
        auto name = projection.Read(values);
        assert(projection.Index(0) == 2 && projection.CanRead());
        assert(name.nominative == L"Лікарня" && name.genitive == L"Лікарні");
        name.nominative = L"Центр";
        projection.Write(name, values);
        assert(values[1] == L"001" && values[2] == L"Центр");
        for (const auto title : { L"Повна назва", L"Missing" }) {
            try {
                const std::array<std::wstring_view, 2> invalid{ L"Повна назва", title };
                const Projection_t rejected{ columns, invalid };
                assert(false);
            } catch (const std::invalid_argument&) {
            }
        }
        try {
            projection.Write(name, std::span{ values }.first(1));
            assert(false);
        } catch (const std::out_of_range&) {
        }
        const Projection_t output{ tests::nameSchema, tests::nameSchema.Names() };
        assert(!output.CanRead());
        output.Write(name, values);
        assert(values[0] == L"Центр" && values[1] == L"Лікарні");
    }
}

int main() {
    tests::CheckForm();
    tests::CheckDocuments();
    tests::CheckOptional();
    tests::CheckProjection();
}