#include <UnitOffice/PersonalEventsBuilder.Core/Data/RecordDesc.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Data/TableDesc.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Sources/PersonalEventsBuilder.Core/Definitions/Personnel.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <cassert>
#include <memory>
#include <string>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace dt = unitoffice::datatransfer::core;
namespace form = peb::presentation::form;
namespace fields = peb::definitions::personnel::fields;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    struct Person {
        std::wstring rank;
        std::wstring fullName;
    };

    namespace tables {
        inline constexpr peb::data::TableDesc<Person> personnel{};
        inline constexpr peb::data::TableDesc<Person> candidates{};
    }

    namespace records {
        inline constexpr peb::data::RecordDesc<Person> reportAuthor{};
    }

    namespace transfers {
        inline constexpr auto load = dt::TransferDesc{
            tables::personnel / &peb::data::Table<Person>::rows >> dt::append >> tables::candidates / &peb::data::Table<Person>::rows
        };

        inline constexpr auto select = dt::TransferDesc{
            tables::candidates >> peb::transfers::operations::SelectRow{ 1 } >> records::reportAuthor
        };

        inline constexpr auto apply = dt::TransferDesc{
            records::reportAuthor / &Person::fullName >> fields::reportName,
            records::reportAuthor / &Person::rank >> fields::reportRank
        };
    }

    form::FormField& GetField(const form::FormLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ groupId, regionId });
        assert(region);
        return *std::get<std::shared_ptr<form::FormField>>(region->data);
    }

    void CheckTypedFields() {
        static constexpr peb::data::FieldDesc<int> source{};
        static constexpr peb::data::FieldDesc<int> target{};
        static constexpr auto copy = dt::TransferDesc{
            source >> dt::replace >> target
        };
        peb::data::Field<int> sourceField{ source, 42 };
        peb::data::Field<int> targetField{ target };
        dt::Transfer::st_Execute(copy, targetField, sourceField);
        assert(targetField.GetValue() == 42);
        assert(&targetField.GetTransferDesc() == &target);
    }

    void CheckTransfers(const form::FormLayout_t& layout) {
        // Переносим набор строк между двумя таблицами одного типа.
        const peb::data::Table<Person> personnel{
            .rows = {
                { L"солдат", L"Перший" },
                { L"майор", L"Другий" },
            },
        };
        peb::data::Table<Person> candidates;
        dt::Transfer{ transfers::load }
            .Bind(tables::personnel, personnel)
            .Bind(tables::candidates, candidates)
            .Execute();
        assert(candidates.rows.size() == 2);

        // Выбранная строка и отдельная запись участвуют в одной транзакции с полями формы.
        auto& name = tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldName);
        auto& reportName = tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldReportName);
        auto& reportRank = tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldReportRank);
        assert(&reportName.GetData().GetTransferDesc() == &fields::reportName);
        assert(&reportRank.GetData().GetTransferDesc() == &fields::reportRank);
        Person reportAuthor;
        dt::Transfer transfer{ transfers::select >> transfers::apply };
        transfer.Bind(tables::candidates, candidates)
            .Bind(records::reportAuthor, reportAuthor)
            .Bind(fields::reportName, reportName.GetData())
            .Bind(fields::reportRank, reportRank.GetData());
        transfer.Execute();
        transfer.Execute();
        assert(reportAuthor.fullName == L"Другий" && reportName.GetValue() == L"Другий");
        assert(reportRank.GetValue() == L"майор" && name.GetValue() == L"First");

        // Отменяем добавление строки и изменение записи при неверном индексе.
        constexpr auto invalidSelection = dt::TransferDesc{
            fields::name >> records::reportAuthor / &Person::fullName,
            records::reportAuthor >> dt::append >> tables::candidates,
            tables::candidates >> peb::transfers::operations::SelectRow{ 3 } >> records::reportAuthor
        };
        try {
            dt::Transfer{ invalidSelection }
                .Bind(fields::name, name.GetData())
                .Bind(records::reportAuthor, reportAuthor)
                .Bind(tables::candidates, candidates)
                .Execute();
            assert(false);
        } catch (const std::out_of_range&) {
            assert(candidates.rows.size() == 2 && reportAuthor.fullName == L"Другий");
        }

        // Проверяем автоматическую идентификацию и откат при запрете второй записи.
        constexpr auto copyName = dt::TransferDesc{
            fields::name >> fields::reportName
        };
        dt::Transfer::st_Execute(copyName, reportName.GetData(), name.GetData());
        assert(reportName.GetValue() == L"First");
        static constexpr peb::data::FieldDesc<std::wstring> locked{};
        static constexpr form::FormFieldLayoutDesc lockedLayout{
            .fieldDesc = locked,
            .regionId = RegionId_t::FieldReportRank,
            .isReadOnly = true,
        };
        form::FormField lockedField{ lockedLayout, peb::enums::Placement::Primary };
        static constexpr auto fail = dt::TransferDesc{
            fields::reportRank >> fields::reportName,
            fields::name >> locked
        };
        try {
            dt::Transfer::st_Execute(fail, name.GetData(), reportName.GetData(), reportRank.GetData(), lockedField.GetData());
            assert(false);
        } catch (const std::logic_error&) {
            assert(reportName.GetValue() == L"First" && lockedField.GetValue().empty());
        }
    }
}

int main() {
    tests::CheckTypedFields();

    // Повторная запись не меняет поле, а запись нового значения запрещена в режиме чтения.
    constexpr form::FormFieldLayoutDesc fieldDesc{
        .fieldDesc = fields::name,
        .regionId = RegionId_t::FieldName,
        .caption = L"Tr_Field_person_fullName",
        .isReadOnly = true,
    };
    form::FormField readOnlyField{ fieldDesc, peb::enums::Placement::Primary };
    assert(readOnlyField.GetDesc().isReadOnly);
    assert(!readOnlyField.SetValue(L""));
    try {
        readOnlyField.SetValue(L"Changed");
        assert(false);
    } catch (const std::logic_error&) {
        assert(readOnlyField.GetValue().empty());
    }

    peb::EventBuilder eventBuilder;
    assert(!eventBuilder.Catalog().Modes().empty());

    // Во всех режимах проверяем наличие основной строки и заданных групп.
    for (const auto& mode : eventBuilder.Catalog().Modes()) {
        eventBuilder.SelectMode(mode.id);
        assert(eventBuilder.SelectedMode().id == mode.id);
        const auto& layout = eventBuilder.GetFormLayout();
        const auto* rankRegion = layout.Find({ GroupId_t::Form, RegionId_t::FieldRank });
        const auto* nameRegion = layout.Find({ GroupId_t::Form, RegionId_t::FieldName });
        assert(rankRegion && nameRegion);
        assert(nameRegion->bounds.x == rankRegion->bounds.x + rankRegion->bounds.width);
        for (const auto groupId : mode.formGroups) {
            assert(std::ranges::any_of(layout.entries, [groupId](const auto& entry) {
                return entry.key && entry.key->group.id == groupId;
            }));
        }
    }

    // При добавлении документа уже введённые значения остаются в форме.
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    const auto first = eventBuilder.GetFormLayout();
    assert(first.Find({ GroupId_t::FormHospital, RegionId_t::FieldHospital }));
    assert(first.Find({ GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate }));
    assert(tests::GetField(first, GroupId_t::FormHospital, RegionId_t::FieldHospital).GetPlacement() == peb::enums::Placement::Left);
    assert(tests::GetField(first, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).GetPlacement() == peb::enums::Placement::Right);
    auto& nameField = tests::GetField(first, GroupId_t::Form, RegionId_t::FieldName);
    assert(nameField.GetPlacement() == peb::enums::Placement::Primary);
    assert(nameField.GetDesc().regionId == RegionId_t::FieldName);
    assert(std::wstring_view{ nameField.GetDesc().caption } == L"Tr_Field_person_fullName");
    assert(&nameField == &tests::GetField(eventBuilder.GetFormLayout(), GroupId_t::Form, RegionId_t::FieldName));
    const bool changed = nameField.SetValue(L"First");
    assert(changed);
    assert(!nameField.SetValue(L"First"));
    tests::CheckTransfers(first);
    eventBuilder.AddDocument();
    const auto& expanded = eventBuilder.GetFormLayout();
    assert(expanded.entries.size() == first.entries.size() + 3);
    assert(tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetPlacement() == peb::enums::Placement::Below);
    tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).SetValue(L"002");
    assert(tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue().empty());

    // Переключение меняет состав полей и сохраняет независимые значения.
    eventBuilder.SelectMode(peb::modes::departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetFormLayout();
    assert(!departure.Find({ GroupId_t::FormHospital, RegionId_t::FieldHospital }));
    assert(departure.Find({ GroupId_t::FormDepartureDate, RegionId_t::FieldDepartureDate }));
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).GetValue().empty());
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(tests::GetField(eventBuilder.GetFormLayout(), GroupId_t::Form, RegionId_t::FieldName).GetValue() == L"First");
    assert(tests::GetField(eventBuilder.GetFormLayout(), GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetValue() == L"002");
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::modes::arrival::st_FromTreatment);
    }
}