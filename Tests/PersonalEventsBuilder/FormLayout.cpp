#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <cassert>
#include <memory>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace form = peb::presentation::form;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    form::FormField& GetField(const form::FormLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ groupId, regionId });
        assert(region);
        return *std::get<std::shared_ptr<form::FormField>>(region->data);
    }
}

int main() {
    // Повторная запись не меняет поле, а запись нового значения запрещена в режиме чтения.
    constexpr form::FormFieldLayoutDesc fieldDesc{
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
    const auto& firstForm = eventBuilder.GetFormLayout();
    const auto first = firstForm;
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
    eventBuilder.AddDocument();
    const auto& expanded = eventBuilder.GetFormLayout();
    assert(expanded.entries.size() == first.entries.size() + 3);
    assert(tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetPlacement() == peb::enums::Placement::Below);
    tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).SetValue(L"002");
    assert(tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue().empty());

    // Переключение меняет состав полей и сохраняет независимые значения.
    eventBuilder.SelectMode(peb::modes::departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetFormLayout();
    assert(&departure != &firstForm);
    assert(!departure.Find({ GroupId_t::FormHospital, RegionId_t::FieldHospital }));
    assert(departure.Find({ GroupId_t::FormDepartureDate, RegionId_t::FieldDepartureDate }));
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).GetValue().empty());
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(&eventBuilder.GetFormLayout() == &firstForm);
    assert(tests::GetField(eventBuilder.GetFormLayout(), GroupId_t::Form, RegionId_t::FieldName).GetValue() == L"First");
    assert(tests::GetField(eventBuilder.GetFormLayout(), GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetValue() == L"002");
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::modes::arrival::st_FromTreatment);
    }
}