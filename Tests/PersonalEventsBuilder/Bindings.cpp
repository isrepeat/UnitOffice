#include <UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>
#include <UnitOffice/Templates.Core/TemplateError.h>
#include <UnitOffice/Bindings.Core/RowProjection.h>
#include <UnitOffice/Bindings.Core/Schema.h>
#include <UnitOffice/Excel.Core/TableSnapshotSet.h>

#include "TestResources.h"

#include <type_traits>
#include <stdexcept>
#include <optional>
#include <cstdlib>
#include <cassert>
#include <cstdio>
#include <array>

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

    constexpr bool IsPathValid() {
        constexpr auto numberPath = bind::root<Record>() / &Record::item / &Item::number;
        constexpr auto originalPath = bind::path<&Record::item, &Item::number>();
        Record record{};
        const auto& constRecord = record;
        static_assert(std::is_same_v<decltype(numberPath.Get(constRecord)), const int&>);
        static_assert(std::is_same_v<decltype(numberPath.Get(record)), int&>);
        numberPath.Set(record, 42);
        return originalPath.Get(constRecord) == 42 && numberPath.Get(constRecord) == 42 && &numberPath.Get(constRecord) == &record.item.number;
    }

    static_assert(tests::IsPathValid());

    constexpr auto DocumentSchema() {
        using Document_t = peb::model::Document;
        return bind::object<Document_t>(
            bind::field<bind::root<Document_t>() / &Document_t::number>(L"number"),
            bind::field<bind::root<Document_t>() / &Document_t::date>(L"date")
        );
    }

    constexpr auto EventSchema() {
        using Person_t = peb::model::Person;
        using Report_t = peb::model::Report;
        using Draft_t = peb::model::EventDraft;
        using Text_t = peb::model::DeclinableText;
        constexpr auto text = bind::object<Text_t>(
            bind::defaultField<bind::root<Text_t>() / &Text_t::nominative>(L"nominative"),
            bind::field<bind::root<Text_t>() / &Text_t::genitive>(L"genitive")
        );
        constexpr auto person = bind::object<Person_t>(
            bind::field(L"fullName", bind::path<&Person_t::fullName>(), text),
            bind::field(L"positionCode", bind::path<&Person_t::positionCode>())
        );
        constexpr auto report = bind::object<Report_t>(
            bind::field(L"author", bind::path<&Report_t::author>(), person)
        );
        return bind::object<Draft_t>(
            bind::field(L"person", bind::path<&Draft_t::person>(), person),
            bind::field<bind::root<Draft_t>() / &Draft_t::report>(L"report", report),
            bind::field<bind::root<Draft_t>() / &Draft_t::report / &Report_t::author / &Person_t::fullName>(L"authorName", text),
            bind::field<bind::root<Draft_t>() / &Draft_t::report / &Report_t::author / &Person_t::rank>(L"authorRank", text),
            bind::collection<bind::root<Draft_t>() / &Draft_t::documents>(L"documents", tests::DocumentSchema())
        );
    }

    void CheckSchema() {
        using Binding_t = bind::Binding<peb::model::EventDraft, std::wstring_view>;
        using Code_t = bind::enums::BindingErrorCode;
        auto result = tests::EventSchema().Resolve<std::wstring_view>(L"report.author.fullName");
        const auto& binding = std::get<Binding_t>(result);
        peb::model::EventDraft firstEventDraft;
        peb::model::EventDraft secondEventDraft;
        firstEventDraft.person.fullName.nominative = L"Other";
        secondEventDraft.report.author.fullName.nominative = L"Author";
        assert(binding.Read(firstEventDraft).empty());
        assert(binding.Read(secondEventDraft) == L"Author");
        secondEventDraft.report.author.rank.nominative = L"Rank";
        const auto authorNameResult = tests::EventSchema().Resolve<std::wstring_view>(L"authorName");
        const auto authorRankResult = tests::EventSchema().Resolve<std::wstring_view>(L"authorRank");
        assert(std::get<Binding_t>(authorNameResult).Read(secondEventDraft) == L"Author");
        assert(std::get<Binding_t>(authorRankResult).Read(secondEventDraft) == L"Rank");
        secondEventDraft.report.author.fullName.genitive = L"Genitive";
        const auto explicitName = tests::EventSchema().Resolve<std::wstring_view>(L"authorName.nominative");
        const auto genitive = tests::EventSchema().Resolve<std::wstring_view>(L"authorName.genitive");
        assert(std::get<Binding_t>(explicitName).Read(secondEventDraft) == binding.Read(secondEventDraft));
        assert(std::get<Binding_t>(genitive).Read(secondEventDraft) == L"Genitive");
        assert(binding.CanWrite() && binding.TryWrite(secondEventDraft, L"New"));
        assert(secondEventDraft.report.author.fullName.nominative == L"New");
        assert(genitive.index() == 0 && std::get<Binding_t>(genitive).TryWrite(secondEventDraft, L"Changed"));
        assert(secondEventDraft.report.author.fullName.genitive == L"Changed");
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
        checkError(L"person.fullName.part", Code_t::UnknownField, 2);
        checkError(L"documents.number", Code_t::CollectionScopeRequired, 0);
        checkError(L"documents", Code_t::CollectionScopeRequired, 0);

        const auto unknown = tests::EventSchema().Resolve<int>(L"report.author.missing");
        const auto& bindingError = std::get<bind::BindingError>(unknown);
        assert(bindingError.segmentName == L"missing" && bindingError.segment == 2);
        assert((bindingError.availableNames == std::vector<std::wstring>{ L"fullName", L"positionCode" }));
        const auto& mismatchError = std::get<bind::BindingError>(mismatch);
        assert(mismatchError.expectedType == typeid(int));
        assert(mismatchError.actualField->typeIndex == typeid(std::wstring));
    }

    void CheckDocuments() {
        using Draft_t = peb::model::EventDraft;
        using Document_t = peb::model::Document;
        using Code_t = bind::enums::BindingErrorCode;
        const auto fields = tests::EventSchema().Describe();
        const auto& documents = fields.back();
        assert(documents.name == L"documents" && documents.fieldKind == bind::enums::FieldKind::Collection);
        assert(documents.typeIndex == typeid(Document_t) && !documents.isOptional);
        assert(documents.children.size() == 2 && documents.children.front().name == L"number");
        assert(fields[1].fieldKind == bind::enums::FieldKind::Object && fields[1].children.front().name == L"author");

        // Оба пути разрешаются до появления данных и переживают временные схемы.
        const auto result = tests::EventSchema().ResolveCollection<Document_t>(L"documents");
        const auto& collectionBinding = std::get<bind::CollectionBinding<Draft_t, Document_t>>(result);
        const auto numberResult = tests::DocumentSchema().Resolve<std::wstring_view>(L"number");
        const auto& numberBinding = std::get<bind::Binding<Document_t, std::wstring_view>>(numberResult);
        Draft_t eventDraft;
        eventDraft.primaryDocument.number = L"primary";
        std::vector<std::wstring> numbers;
        auto append = [&](const Document_t& document) {
            numbers.emplace_back(numberBinding.Read(document));
        };
        assert(collectionBinding.ForEach(eventDraft, append) && numbers.empty());
        eventDraft.documents.emplace_back().number = L"002";
        eventDraft.documents.emplace_back().number = L"001";
        assert(collectionBinding.ForEach(eventDraft, append));
        assert((numbers == std::vector<std::wstring>{ L"002", L"001" }));
        const auto wrongItem = tests::EventSchema().ResolveCollection<Item>(L"documents");
        assert(std::get<bind::BindingError>(wrongItem).bindingErrorCode == Code_t::TypeMismatch);
        const auto wrongKind = tests::EventSchema().ResolveCollection<Document_t>(L"person.fullName");
        assert(std::get<bind::BindingError>(wrongKind).bindingErrorCode == Code_t::NotCollection);
    }

    struct Section {
        std::optional<std::wstring> title;
        int count{};
        std::optional<std::vector<Item>> items;
    };

    struct Page {
        std::optional<Section> section;
    };

    void CheckOptional() {
        constexpr auto itemSchema = bind::object<Item>(
            bind::field(L"number", bind::path<&Item::number>())
        );
        constexpr auto sectionSchema = bind::object<Section>(
            bind::field(L"title", bind::path<&Section::title>()),
            bind::field(L"count", bind::path<&Section::count>()),
            bind::collection(L"items", bind::path<&Section::items>(), itemSchema)
        );
        constexpr auto pageSchema = bind::object<Page>(
            bind::field(L"section", bind::path<&Page::section>(), sectionSchema)
        );
        const auto fields = pageSchema.Describe();
        assert(fields.front().isOptional && fields.front().children.front().isOptional);
        assert(!fields.front().children[1].isOptional && fields.front().children[2].isOptional);
        const auto required = pageSchema.Resolve<int>(L"section.count");
        assert(std::get<bind::BindingError>(required).bindingErrorCode == bind::enums::BindingErrorCode::OptionalRequired);

        // Отсутствие родителя распространяется на все дочерние привязки.
        const auto title = std::get<0>(pageSchema.Resolve<std::optional<std::wstring_view>>(L"section.title"));
        const auto count = std::get<0>(pageSchema.Resolve<std::optional<int>>(L"section.count"));
        const auto items = std::get<0>(pageSchema.ResolveCollection<Item>(L"section.items"));
        Page page;
        const auto titleWriter = std::get<0>(pageSchema.Resolve<std::optional<std::wstring>>(L"section.title"));
        assert(titleWriter.CanWrite() && !titleWriter.TryWrite(page, L"Missing") && !page.section);
        int sum = 0;
        auto add = [&](const Item& item) {
            sum += item.number;
        };
        assert(!title.Read(page) && !count.Read(page) && !items.ForEach(page, add));
        auto& section = page.section.emplace();
        assert(!title.Read(page) && count.Read(page) == 0 && !items.ForEach(page, add));
        assert(titleWriter.TryWrite(page, L"Present") && title.Read(page) == L"Present");
        assert(titleWriter.TryWrite(page, std::nullopt) && !title.Read(page));
        section.title.emplace();
        section.items.emplace();
        assert(title.Read(page).value().empty() && items.ForEach(page, add) && sum == 0);
        section.title = L"Title";
        section.items->push_back({ 42 });
        assert(title.Read(page) == L"Title" && items.ForEach(page, add) && sum == 42);
        page.section.reset();
        assert(!title.Read(page) && !items.ForEach(page, add));
    }

    void CheckProjection() {
        using Draft_t = peb::model::EventDraft;
        using Projection_t = bind::RowProjection<Draft_t, std::wstring>;
        constexpr auto draft = bind::root<Draft_t>();
        constexpr auto hospital = draft / &Draft_t::hospital;
        constexpr auto schema = bind::object<Draft_t>(
            bind::field<hospital / &peb::model::Hospital::name / &peb::model::DeclinableText::genitive>(L"Hospital name"),
            bind::field<draft / &Draft_t::eventDate>(L"Date")
        );
        const std::array<std::wstring_view, 3> headers{ L"Date", L"Other", L"Hospital name" };
        const Projection_t projection{ schema, headers };
        assert(projection.CanImport() && projection.ColumnIndex(0) == 2);
        std::array<std::wstring, 3> row{ L"01", L"Keep", L"Name" };
        auto eventDraft = projection.ReadRow(row);
        assert(eventDraft.eventDate == L"01" && eventDraft.hospital.name.genitive == L"Name");
        eventDraft.eventDate = L"02";
        eventDraft.hospital.name.genitive = L"New";
        projection.WriteRow(eventDraft, row);
        assert(row[0] == L"02" && row[1] == L"Keep" && row[2] == L"New");

        // Ошибки схемы и длины строки выявляются до изменения ячеек.
        for (const auto name : { L"Hospital name", L"Missing" }) {
            try {
                const std::array<std::wstring_view, 2> invalid{ L"Hospital name", name };
                const Projection_t rejected{ schema, invalid };
                assert(false);
            } catch (const std::invalid_argument&) {
            }
        }
        try {
            eventDraft.eventDate = L"03";
            projection.WriteRow(eventDraft, std::span{ row }.first(1));
            assert(false);
        } catch (const std::out_of_range&) {
            assert(row[0] == L"02");
        }

        struct ReadOnly {
            const int number = 42;
        };
        constexpr auto readOnlySchema = bind::object<ReadOnly>(
            bind::field<bind::root<ReadOnly>() / &ReadOnly::number>(L"number")
        );
        auto number = std::get<0>(readOnlySchema.Resolve<int>(L"number"));
        ReadOnly readOnly;
        constexpr std::array<std::wstring_view, 1> numberHeader{ L"number" };
        const bind::RowProjection<ReadOnly, int> exportOnly{ readOnlySchema, numberHeader };
        std::array<int, 1> output{};
        exportOnly.WriteRow(readOnly, output);
        assert(!exportOnly.CanImport() && output.front() == 42);
        assert(!number.CanWrite() && !number.TryWrite(readOnly, 0) && number.Read(readOnly) == 42);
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
        auto addForms = [&](const wchar_t* id, const wchar_t* key, const wchar_t* genitive) {
            tables.emplace(
                id,
                Table_t::st_FromRows(
                    { L"Key", L"Родовий", L"Давальний", L"Знахідний" },
                    { { key, genitive, L"Dative", L"Accusative" } }
                )
            );
        };
        addForms(L"Names", L"123", L"NameGen");
        addForms(L"Ranks", L"Rank", L"RankGen");
        addForms(L"Positions", L"0012", L"TitleGen");
        tables.emplace(
            L"Hospitals",
            Table_t::st_FromRows(
                { L"Позначення", L"Назва", L"Знахідний", L"Родовий" },
                { { L"MC", L"Medical Centre", L"CentreAcc", L"CentreGen" } }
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
        const auto expected = &value == &draft.hospital.name.nominative ? 2 : &value == &draft.report.author.fullName.nominative ? 3 : 5;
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

int wmain(int argc, wchar_t** argv) {
    ::_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    tests::CheckSchema();
    tests::CheckDocuments();
    tests::CheckOptional();
    tests::CheckProjection();

    // Основной и дополнительный документы используют один путь с разными корнями.
    peb::udk::OperationManager operations{ [] {} };
    // Необязательная проверка локальных книг без вывода персональных данных.
    if (argc == 2) {
        peb::EventBuilder live{ argv[1], operations, tests::LookupResource, [] {} };
        live.SelectMode(peb::modes::arrival::st_FromTreatment);
        auto load = live.BeginSourceLoad();
        load.apply(load.execute({}));
        const auto& eventDraft = live.Draft();
        auto search = [&](const std::wstring& text, const wchar_t* query) {
            const auto& field = tests::Field(live, text);
            field.SetValue(query);
            auto operation = live.ConfirmField(*field.fieldValue);
            assert(operation);
            return operation->execute({});
        };
        int names = 0, ranks = 0, positions = 0, hospitals = 0;
        for (const auto& candidate : search(eventDraft.person.fullName.nominative, L"ен")) {
            names += !candidate.name.accusative.empty();
            ranks += !candidate.rank.genitive.empty();
            positions += !candidate.positionTitle.genitive.empty();
        }
        for (const auto& candidate : search(eventDraft.hospital.name.nominative, L"лікар")) {
            hospitals += !candidate.sourcePlace.genitive.empty();
        }
        std::printf("Names %d, ranks %d, positions %d, hospitals %d\n", names, ranks, positions, hospitals);
        return names && ranks && positions && hospitals ? 0 : 1;
    }

    int draftChanges = 0;
    peb::EventBuilder builder{
        L"Test.xlsx",
        operations,
        tests::LookupResource,
        [&] {
            ++draftChanges;
        }
    };
    builder.SelectMode(peb::modes::statuschange::st_TreatmentToMedicalLeave);
    builder.BeginSourceLoad().apply(tests::Sources());
    const auto& draft = builder.Draft();
    assert(draftChanges == 0);
    const auto primaryNumber = tests::Field(builder, draft.primaryDocument.number);
    primaryNumber.SetValue(L"001");
    primaryNumber.SetValue(L"001");
    assert(draftChanges == 1);
    tests::Field(builder, draft.documents.front().number).SetValue(L"002");
    assert(draftChanges == 2);
    builder.AddDocument();
    assert(draftChanges == 3);
    tests::Field(builder, draft.documents.back().number).SetValue(L"003");
    assert(draftChanges == 4);

    // Совпадающие строки принадлежат разным участникам.
    const auto& author = draft.report.author;
    tests::Field(builder, draft.person.fullName.nominative).SetValue(L"ex");
    tests::Field(builder, author.fullName.nominative).SetValue(L"ex");
    for (const auto* value : { &author.rank.nominative, &author.positionCode, &draft.person.rank.nominative, &draft.hospital.shortName }) {
        const auto& field = tests::Field(builder, *value);
        assert(!field.triggersCandidateSearch && !builder.ConfirmField(*field.fieldValue));
    }
    int notifications = 0;
    auto subscription = tests::Field(builder, author.fullName.nominative).fieldValue->Subscribe([&] {
        assert(author.rank.nominative == L"Rank" && author.positionCode == L"0012");
        ++notifications;
    });
    const auto beforeCandidate = draftChanges;
    tests::Select(builder, author.fullName.nominative);
    assert(author.fullName.nominative == L"Example" && draft.person.fullName.nominative == L"ex" && draft.person.rank.nominative.empty());
    tests::Select(builder, author.fullName.nominative);
    assert(notifications == 1 && draftChanges == beforeCandidate + 1);

    // Последующие поиски не меняют чужие поля.
    tests::Field(builder, draft.hospital.name.nominative).SetValue(L"MED");
    tests::Select(builder, draft.hospital.name.nominative);
    assert(draft.person.fullName.nominative == L"ex" && author.fullName.nominative == L"Example");
    tests::Select(builder, draft.person.fullName.nominative);
    assert(draft.person.taxId == L"123" && draft.person.positionTitle.nominative == L"Title");
    assert(draft.person.fullName.nominative == L"Example" && draft.person.positionCode == L"0012");
    assert(draft.hospital.name.nominative == L"Medical Centre" && draft.hospital.shortName == L"MC");
    assert(draft.primaryDocument.number == L"001");
    assert(draft.documents.front().number == L"002" && draft.documents.back().number == L"003");

    assert(author.fullName.genitive == L"NameGen" && author.rank.genitive == L"RankGen");
    assert(draft.person.positionTitle.genitive == L"TitleGen" && draft.person.fullName.dative == L"Dative");
    assert(draft.hospital.name.accusative == L"CentreAcc");
    const auto& hospital = tests::Field(builder, draft.hospital.name.nominative);
    hospital.SetValue(L"Medical Centre");
    assert(draft.hospital.name.genitive == L"CentreGen");
    hospital.SetValue(L"MED");
    assert(draft.hospital.name.genitive.empty() && draft.hospital.name.accusative.empty());
    hospital.SetValue(L"Medical Centre");
    const auto beforeRestore = draftChanges;
    tests::Select(builder, draft.hospital.name.nominative);
    assert(draft.hospital.name.genitive == L"CentreGen" && draftChanges == beforeRestore + 1);

    // Предпросмотр фиксирует значения до фонового выполнения.
    const std::wstring directory = L"Sources/Windows/PersonalEventsBuilder/Templates";
    const auto beforeModeChange = draftChanges;
    assert(builder.SelectedMode().previewTemplateId.empty());
    builder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(draftChanges == beforeModeChange + 1);
    primaryNumber.SetValue(L"004");
    assert(draftChanges == beforeModeChange + 1);
    const auto& arrival = builder.Draft();
    tests::Field(builder, arrival.person.fullName.nominative).SetValue(L"First");
    tests::Field(builder, arrival.report.author.fullName.nominative).SetValue(L"Author");
    tests::Field(builder, arrival.hospital.name.nominative).SetValue(L"Hospital");
    tests::Field(builder, arrival.eventDate).SetValue(L"15.12.2026");
    std::wstring preview;
    auto apply = [&preview](std::wstring text) {
        preview = std::move(text);
    };
    {
        auto operation = builder.BeginPreview(directory, false, apply);
        const auto active = operations.GetActiveOperations();
        assert(active.size() == 1 && active.front().cancellable);
        assert(active.front().operationTypeId == static_cast<std::int32_t>(peb::enums::OperationType::RenderPreview));
        tests::Field(builder, arrival.person.fullName.nominative).SetValue(L"Second");
        operation.apply(operation.execute(operation.operationScope.StopToken()));
        assert(preview.find(L"First") != std::wstring::npos);
        assert(preview.find(L"Second") == std::wstring::npos && preview.find(L"Author") != std::wstring::npos);
        assert(preview == L"З 15 грудня 2026 року:\n\nЗ hospital:\n\nFirst.\n\nПідстава: рапорт Author.");
    }

    // Новый запрос и смена режима отменяют незавершённые операции.
    {
        auto first = builder.BeginPreview(directory, false, apply);
        auto second = builder.BeginPreview(directory, false, apply);
        assert(first.operationScope.StopToken().stop_requested());
        assert(!second.operationScope.StopToken().stop_requested());
        assert(first.execute(first.operationScope.StopToken()).empty());
        builder.SelectMode(peb::modes::departure::st_ToMedicalLeave);
        assert(second.operationScope.StopToken().stop_requested());
    }
    assert(operations.GetActiveOperations().empty());

    // Возврат в режим, ошибка загрузки и восстановление.
    builder.SelectMode(peb::modes::arrival::st_FromTreatment);
    auto render = [&](const std::wstring& path, bool reload) {
        auto operation = builder.BeginPreview(path, reload, apply);
        operation.apply(operation.execute(operation.operationScope.StopToken()));
    };
    render(directory, false);
    assert(preview.find(L"Second") != std::wstring::npos);
    preview.clear();
    try {
        render(directory + L"/missing", true);
        assert(false);
    } catch (const unitoffice::templates::core::TemplateError& templateError) {
        assert(templateError.message.find(L"FromTreatment.xml") != std::wstring::npos);
        assert(operations.GetLastFailed() && preview.empty());
    }
    render(directory, true);
    assert(!operations.GetLastFailed() && !preview.empty());
    tests::Field(builder, arrival.person.fullName.nominative).SetValue(L"ex");
    tests::Select(builder, arrival.person.fullName.nominative);
    tests::Field(builder, arrival.hospital.name.nominative).SetValue(L"MED");
    tests::Select(builder, arrival.hospital.name.nominative);
    render(directory, false);
    assert(preview.find(L"З centreGen:") != std::wstring::npos);
    assert(preview.find(L"rankGen Accusative, 123, titleGen.") != std::wstring::npos);
    tests::Field(builder, arrival.report.author.fullName.nominative).SetValue(L"ex");
    tests::Select(builder, arrival.report.author.fullName.nominative);
    render(directory, false);
    assert(preview.ends_with(L"Підстава: рапорт rankGen NameGen."));
    tests::Field(builder, arrival.person.rank.nominative).SetValue(L"");
    tests::Field(builder, arrival.person.fullName.nominative).SetValue(L"Іваненко Іван Петрович");
    tests::Field(builder, arrival.report.author.fullName.nominative).SetValue(L"САМ");
    tests::Field(builder, arrival.report.incomingNumber).SetValue(L"012");
    tests::Field(builder, arrival.primaryDocument.type).SetValue(L"Довідка");
    tests::Field(builder, arrival.primaryDocument.number).SetValue(L"7");
    builder.AddDocument();
    tests::Field(builder, arrival.documents.back().type).SetValue(L"Без реквізитів");
    builder.AddDocument();
    tests::Field(builder, arrival.documents.back().type).SetValue(L"Виписка");
    tests::Field(builder, arrival.documents.back().date).SetValue(L"10.12.2026");
    render(directory, false);
    assert(preview.ends_with(L"Підстава: рапорт Іваненко І. П. (вх. № 012); довідка № 7; виписка від 10.12.2026."));
    assert(operations.GetActiveOperations().empty());
}