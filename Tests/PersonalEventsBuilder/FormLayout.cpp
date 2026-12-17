#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include <algorithm>
#include <stdexcept>
#include <cassert>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace forms = peb::presentation::forms;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    std::wstring& Value(const forms::FormLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ groupId, regionId });
        assert(region);
        return *std::get<forms::FormFieldDesc>(region->data).value;
    }
}

int main() {
    peb::EventBuilder eventBuilder;
    assert(!eventBuilder.Catalog().Modes().empty());

    // Во всех режимах проверяем наличие основной строки и заданных групп.
    for (const auto& mode : eventBuilder.Catalog().Modes()) {
        eventBuilder.SelectMode(mode.id);
        assert(eventBuilder.SelectedMode().id == mode.id);
        const auto& layout = eventBuilder.GetFormLayout();
        assert(layout.Find({ GroupId_t::Form, RegionId_t::FieldName }));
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
    tests::Value(first, GroupId_t::Form, RegionId_t::FieldName) = L"First";
    eventBuilder.AddDocument();
    const auto& expanded = eventBuilder.GetFormLayout();
    assert(expanded.entries.size() == first.entries.size() + 3);
    tests::Value(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber) = L"002";
    assert(tests::Value(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).empty());

    // Переключение меняет состав полей и сохраняет независимые значения.
    eventBuilder.SelectMode(peb::modes::departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetFormLayout();
    assert(!departure.Find({ GroupId_t::FormHospital, RegionId_t::FieldHospital }));
    assert(departure.Find({ GroupId_t::FormDepartureDate, RegionId_t::FieldDepartureDate }));
    assert(tests::Value(departure, GroupId_t::Form, RegionId_t::FieldName).empty());
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(tests::Value(eventBuilder.GetFormLayout(), GroupId_t::Form, RegionId_t::FieldName) == L"First");
    assert(tests::Value(eventBuilder.GetFormLayout(), GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber) == L"002");
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::modes::arrival::st_FromTreatment);
    }
}