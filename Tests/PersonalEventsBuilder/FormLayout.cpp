#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Style/StyleResolver.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <cassert>
#include <memory>
#include <vector>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace form = peb::presentation::form;
namespace workspace = peb::presentation::workspace;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    struct Element {
        int id;
    };
}

namespace unitoffice::personaleventsbuilder::core::presentation::style {
    template<>
    struct StyleTraits<tests::Element> {
        static constexpr Style defaults{ .width = 1, .height = 3 };
        static constexpr StyleRule<tests::Element> rules[] = {
            { { 7 }, { .width = 4 } },
        };

        static constexpr int Key(const tests::Element& element) {
            return element.id;
        }
    };
}

namespace tests {
    constexpr auto custom = peb::presentation::style::StyleResolver::st_Resolve(Element{ 7 });
    static_assert(custom.width == 4 && custom.height == 3);
    static_assert(peb::presentation::style::StyleResolver::st_Resolve(Element{ 8 }).width == 1);

    void CheckTableStyles() {
        const auto table = unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            { L"position", L"unknown", L"rank", L"fullName", L"taxId" },
            {}
        );
        const auto geometry = workspace::TableGeometry::st_Create(table);
        assert((geometry.columnWidths == std::vector<int>{ 4, 2, 2, 4, 2 }));
        assert(geometry.rowHeights.empty() && geometry.headerHeight == 5);
    }

    workspace::FieldContent& GetField(const workspace::GridLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ groupId, regionId });
        assert(region);
        return *std::get<std::shared_ptr<workspace::FieldContent>>(region->content);
    }
}

int main() {
    tests::CheckTableStyles();

    // Повторная запись не меняет поле, а запись нового значения запрещена в режиме чтения.
    constexpr form::FormFieldLayoutDesc fieldDesc{
        .regionId = RegionId_t::FieldName,
        .caption = L"Tr_Field_person_fullName",
        .isReadOnly = true,
    };
    workspace::FieldContent readOnlyField{ fieldDesc, peb::enums::Placement::Primary };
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
        const auto& layout = eventBuilder.GetWorkspaceLayout().form;
        const auto* rankRegion = layout.Find({ GroupId_t::Form, RegionId_t::FieldRank });
        const auto* nameRegion = layout.Find({ GroupId_t::Form, RegionId_t::FieldName });
        assert(rankRegion && nameRegion);
        assert(nameRegion->bounds.x == rankRegion->bounds.x + rankRegion->bounds.width);

        // Кнопка добавления документа должна стоять над полем типа документа.
        const auto* document = layout.Find({ GroupId_t::Form, RegionId_t::FieldDocumentType });
        const auto* button = layout.Find({ GroupId_t::FormBtnDocument, RegionId_t::FieldBtnAddDocument });
        assert(document && button);
        assert(std::get<workspace::ButtonContent>(button->content).id == RegionId_t::FieldBtnAddDocument);
        assert(button->bounds.width == 1 && button->bounds.height == 1);
        assert(button->bounds.x == document->bounds.x);
        assert(button->bounds.y + button->bounds.height == document->bounds.y);

        for (const auto groupId : mode.formGroups) {
            if (groupId == GroupId_t::FormEventPlace) {
                assert(tests::GetField(layout, groupId, RegionId_t::FieldEventPlace).GetPlacement() == peb::enums::Placement::Left);
            }
            assert(std::ranges::any_of(layout.entries, [groupId](const auto& entry) {
                return entry.key && entry.key->group.id == groupId;
            }));
        }
    }

    // При добавлении документа уже введённые значения остаются в форме.
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    const auto& firstForm = eventBuilder.GetWorkspaceLayout().form;
    const auto& firstCandidates = eventBuilder.GetWorkspaceLayout().candidates;
    assert(firstCandidates.entries.size() == 1);
    const auto& region = firstCandidates.entries.front().region;
    const auto& table = std::get<workspace::TableContent>(region.content);
    assert(table.data->ColumnCount() == 4 && table.data->RowCount() == 5);
    assert(table.data->RowAt(0)[1] == L"Кандидат 1");
    assert((table.geometry.columnWidths == std::vector<int>{ 2, 4, 2, 4 }));
    assert(table.geometry.rowHeights == std::vector<int>(5, 6));
    assert(region.bounds.width == 12 && region.bounds.height == 35);
    auto invalid = table;
    assert(invalid.data == table.data);
    invalid.geometry.rowHeights.pop_back();
    try {
        invalid.Bounds();
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(table.geometry.rowHeights.size() == 5);
    }
    const auto* firstTable = firstCandidates.entries.data();
    const auto first = firstForm;
    assert(first.Find({ GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate }));
    assert(tests::GetField(first, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).GetPlacement() == peb::enums::Placement::Right);
    auto& nameField = tests::GetField(first, GroupId_t::Form, RegionId_t::FieldName);
    assert(nameField.GetPlacement() == peb::enums::Placement::Primary);
    assert(nameField.GetDesc().regionId == RegionId_t::FieldName);
    assert(std::wstring_view{ nameField.GetDesc().caption } == L"Tr_Field_person_fullName");
    assert(&nameField == &tests::GetField(eventBuilder.GetWorkspaceLayout().form, GroupId_t::Form, RegionId_t::FieldName));
    const bool changed = nameField.SetValue(L"First");
    assert(changed);
    assert(!nameField.SetValue(L"First"));
    eventBuilder.AddDocument();
    assert(&eventBuilder.GetWorkspaceLayout().candidates == &firstCandidates);
    assert(eventBuilder.GetWorkspaceLayout().candidates.entries.data() == firstTable);
    const auto& expanded = eventBuilder.GetWorkspaceLayout().form;
    assert(expanded.entries.size() == first.entries.size() + 3);
    assert(tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetPlacement() == peb::enums::Placement::Below);
    tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).SetValue(L"002");
    assert(tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue().empty());

    // Переключение меняет состав полей и сохраняет независимые значения.
    eventBuilder.SelectMode(peb::modes::departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetWorkspaceLayout().form;
    assert(&departure != &firstForm);
    assert(&eventBuilder.GetWorkspaceLayout().candidates != &firstCandidates);
    assert(!departure.Find({ GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate }));
    assert(departure.Find({ GroupId_t::FormDepartureDate, RegionId_t::FieldDepartureDate }));
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).GetValue().empty());
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(&eventBuilder.GetWorkspaceLayout().form == &firstForm);
    assert(&eventBuilder.GetWorkspaceLayout().candidates == &firstCandidates);
    assert(eventBuilder.GetWorkspaceLayout().candidates.entries.data() == firstTable);
    assert(tests::GetField(eventBuilder.GetWorkspaceLayout().form, GroupId_t::Form, RegionId_t::FieldName).GetValue() == L"First");
    assert(tests::GetField(eventBuilder.GetWorkspaceLayout().form, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetValue() == L"002");
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::modes::arrival::st_FromTreatment);
    }
}