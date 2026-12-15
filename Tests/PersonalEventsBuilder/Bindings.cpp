#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>
#include <UnitOffice/Bindings.Core/Schema.h>
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include <type_traits>
#include <stdexcept>
#include <cassert>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace bind = unitoffice::bindings::core;
namespace excel = unitoffice::excel::core;

namespace tests {
    struct Item {
        int number;
    };

    struct Record {
        Item item;
    };

    constexpr bool CheckPath() {
        constexpr auto numberPath = bind::root<Record>() / &Record::item / &Item::number;
        constexpr auto originalPath = bind::path<&Record::item, &Item::number>();
        Record record{};
        const auto& constRecord = record;
        static_assert(std::is_same_v<decltype(numberPath.Get(constRecord)), const int&>);
        static_assert(std::is_same_v<decltype(numberPath.Get(record)), int&>);
        numberPath.Set(record, 42);
        return originalPath.Get(constRecord) == 42 && numberPath.Get(constRecord) == 42 && &numberPath.Get(constRecord) == &record.item.number;
    }

    static_assert(tests::CheckPath());

    constexpr auto EventSchema() {
        using Person_t = peb::model::Person;
        using Report_t = peb::model::Report;
        using Draft_t = peb::model::EventDraft;
        constexpr auto person = bind::object<Person_t>(
            bind::field(L"fullName", bind::path<&Person_t::fullName>()),
            bind::field(L"positionCode", bind::path<&Person_t::positionCode>())
        );
        constexpr auto report = bind::object<Report_t>(
            bind::field(L"author", bind::path<&Report_t::author>(), person)
        );
        return bind::object<Draft_t>(
            bind::field(L"person", bind::path<&Draft_t::person>(), person),
            bind::field<bind::root<Draft_t>() / &Draft_t::report>(L"report", report),
            bind::field<bind::root<Draft_t>() / &Draft_t::report / &Report_t::author / &Person_t::fullName>(L"authorName"),
            bind::field<bind::root<Draft_t>() / &Draft_t::report / &Report_t::author / &Person_t::rank>(L"authorRank")
        );
    }

    void CheckSchema() {
        using Binding_t = bind::Binding<peb::model::EventDraft, std::wstring_view>;
        using Code_t = bind::enums::BindingErrorCode;
        auto result = tests::EventSchema().Resolve<std::wstring_view>(L"report.author.fullName");
        const auto& binding = std::get<Binding_t>(result);
        peb::model::EventDraft firstEventDraft;
        peb::model::EventDraft secondEventDraft;
        firstEventDraft.person.fullName = L"Other";
        secondEventDraft.report.author.fullName = L"Author";
        assert(binding.Read(firstEventDraft).empty());
        assert(binding.Read(secondEventDraft) == L"Author");
        secondEventDraft.report.author.rank = L"Rank";
        const auto authorNameResult = tests::EventSchema().Resolve<std::wstring_view>(L"authorName");
        const auto authorRankResult = tests::EventSchema().Resolve<std::wstring_view>(L"authorRank");
        assert(std::get<Binding_t>(authorNameResult).Read(secondEventDraft) == L"Author");
        assert(std::get<Binding_t>(authorRankResult).Read(secondEventDraft) == L"Rank");
        auto mismatch = tests::EventSchema().Resolve<int>(L"person.fullName");
        assert(std::get<bind::BindingError>(mismatch).bindingErrorCode == Code_t::TypeMismatch);

        auto checkError = [](std::wstring_view path, Code_t bindingErrorCode, std::size_t segment) {
            auto resolution = tests::EventSchema().Resolve<std::wstring_view>(path);
            const auto& bindingError = std::get<bind::BindingError>(resolution);
            assert(bindingError.path == path && bindingError.bindingErrorCode == bindingErrorCode && bindingError.segment == segment);
        };
        checkError(L"person.taxId", Code_t::UnknownField, 1);
        checkError(L"report..fullName", Code_t::InvalidPath, 1);
        checkError(L"report.author", Code_t::TypeMismatch, 1);
        checkError(L"person.fullName.part", Code_t::NotObject, 1);
    }

    std::shared_ptr<const excel::TableSnapshotSet> Sources() {
        using Table_t = excel::Table<std::wstring>;
        excel::TableSnapshotSet::Tables_t tables;
        tables.emplace(
            L"Personnel",
            Table_t::st_FromRows(
                { L"ІПН", L"Посада", L"Код посади", L"Військове звання фактично", L"Прізвище, ім’я, по батькові" },
                { { L"123", L"Title", L"0012", L"Rank", L"Example" } }
            )
        );
        tables.emplace(
            L"Hospitals",
            Table_t::st_FromRows(
                { L"Позначення", L"Назва" },
                { { L"MC", L"Medical Centre" } }
            )
        );
        return std::make_shared<const excel::TableSnapshotSet>(1, std::move(tables));
    }

    const peb::presentation::forms::FormFieldDesc& Field(const peb::EventBuilder& eventBuilder, const std::wstring& value) {
        for (const auto& entry : eventBuilder.GetFormLayout().entries) {
            const auto* field = std::get_if<peb::presentation::forms::FormFieldDesc>(&entry.region.data);
            if (field && &field->fieldValue->Get() == &value) {
                return *field;
            }
        }
        throw std::logic_error("Missing field");
    }

    void Select(peb::EventBuilder& eventBuilder, const std::wstring& value) {
        const auto& field = tests::Field(eventBuilder, value);
        assert(field.triggersCandidateSearch);
        auto operation = eventBuilder.ConfirmField(*field.fieldValue);
        assert(operation);
        auto candidates = operation->execute({});
        assert(candidates.size() == 1);
        operation->apply(std::move(candidates));
        const auto layout = eventBuilder.GetCandidateLayout();
        assert(!layout.entries.empty());
        const auto& table = std::get<peb::presentation::tables::PresentedTable>(layout.entries.front().region.data).table;
        const auto& draft = eventBuilder.Draft();
        const auto expected = &value == &draft.hospital.name ? 2 : &value == &draft.report.author.fullName ? 3 : 5;
        int populated = 0;
        for (const auto& cell : table.RowAt(0)) {
            if (!cell.empty()) {
                ++populated;
            }
        }
        assert(populated == expected);
        eventBuilder.ApplyCandidate(0);
    }
}

int main() {
    tests::CheckSchema();

    // Основной и дополнительный документы используют один путь с разными корнями.
    peb::udk::OperationManager operations{ [] {} };
    peb::EventBuilder builder{ L"Test.xlsx", operations };
    builder.SelectMode(peb::modes::statuschange::st_TreatmentToMedicalLeave);
    builder.BeginSourceLoad().apply(tests::Sources());
    const auto& draft = builder.Draft();
    tests::Field(builder, draft.primaryDocument.number).SetValue(L"001");
    tests::Field(builder, draft.documents.front().number).SetValue(L"002");
    builder.AddDocument();
    tests::Field(builder, draft.documents.back().number).SetValue(L"003");

    // Совпадающие строки принадлежат разным участникам.
    const auto& author = draft.report.author;
    tests::Field(builder, draft.person.fullName).SetValue(L"ex");
    tests::Field(builder, author.fullName).SetValue(L"ex");
    for (const auto* value : { &author.rank, &author.positionCode, &draft.person.rank, &draft.hospital.shortName }) {
        const auto& field = tests::Field(builder, *value);
        assert(!field.triggersCandidateSearch && !builder.ConfirmField(*field.fieldValue));
    }
    int notifications = 0;
    auto subscription = tests::Field(builder, author.fullName).fieldValue->Subscribe([&] {
        assert(author.rank == L"Rank" && author.positionCode == L"0012");
        ++notifications;
    });
    tests::Select(builder, author.fullName);
    assert(author.fullName == L"Example" && draft.person.fullName == L"ex" && draft.person.rank.empty());
    tests::Select(builder, author.fullName);
    assert(notifications == 1);

    // Последующие поиски не меняют чужие поля.
    tests::Field(builder, draft.hospital.name).SetValue(L"MED");
    tests::Select(builder, draft.hospital.name);
    assert(draft.person.fullName == L"ex" && author.fullName == L"Example");
    tests::Select(builder, draft.person.fullName);
    assert(draft.person.taxId == L"123" && draft.person.positionTitle == L"Title");
    assert(draft.person.fullName == L"Example" && draft.person.positionCode == L"0012");
    assert(draft.hospital.name == L"Medical Centre" && draft.hospital.shortName == L"MC");
    assert(draft.primaryDocument.number == L"001");
    assert(draft.documents.front().number == L"002" && draft.documents.back().number == L"003");
}