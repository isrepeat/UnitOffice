#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Style/StyleResolver.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridCompositor.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Builders/TableBuilder.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Builders/FormBuilder.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Grid/GridLayout.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <cassert>
#include <utility>
#include <limits>
#include <memory>
#include <vector>
#include <array>
#include <tuple>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace form = peb::presentation::form;
namespace grid = peb::presentation::grid;
namespace workspace = peb::presentation::workspace;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    struct Element : grid::GridElement<Element> {
        int id;

        constexpr Element(int id) : id{ id } {
        }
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

    namespace concepts {
        template<typename TElement>
        concept IsRowArgument = requires(TElement&& element) {
            grid::GridCompositor::st_Row(std::forward<TElement>(element));
        };
    }

    static_assert(concepts::IsRowArgument<const Element&>);
    static_assert(!concepts::IsRowArgument<Element>);
    static_assert(!concepts::IsRowArgument<const int&>);
    static_assert(!concepts::IsRowArgument<const unitoffice::excel::core::Column&>);

    void CheckComposition() {
        // Равные по значению декларации различаются по адресу.
        static constexpr Element first{ 7 };
        static constexpr Element second{ 8 };
        static constexpr Element third{ 7 };
        constexpr auto row = grid::GridCompositor::st_Row(first, second, third);
        constexpr auto column = grid::GridCompositor::st_Column(first, second, third);
        static_assert(row[first] == grid::GridArea{ 0, 0, 4, 3 });
        static_assert(row[third] == grid::GridArea{ 5, 0, 4, 3 });
        static_assert(column[second] == grid::GridArea{ 0, 3, 1, 3 });
        static_assert(column[third] == grid::GridArea{ 0, 6, 4, 3 });

        // Привязки сохраняют промежутки, свободные элементы следуют за ближайшим правым краем.
        constexpr auto aligned = grid::GridCompositor::st_Row(
            grid::GridCompositor::st_Align(first, { -2, 2 }),
            second,
            grid::GridCompositor::st_Align(third, { 3, 2 })
        );
        static_assert(aligned[first] == grid::GridArea{ -2, 0, 2, 3 });
        static_assert(aligned[second] == grid::GridArea{ 0, 0, 1, 3 });
        static_assert(aligned[third] == grid::GridArea{ 3, 0, 2, 3 });
        constexpr auto vertical = grid::GridCompositor::st_Column(
            first,
            grid::GridCompositor::st_Align(second, { 4, 2 })
        );
        static_assert(vertical[second] == grid::GridArea{ 0, 4, 1, 2 });
        try {
            grid::GridCompositor::st_Row(first, grid::GridCompositor::st_Align(second, { 3, 2 }));
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        // Явные размеры можно компоновать без специализации стилей.
        static constexpr grid::GridSize small{ 2, 1 };
        static constexpr grid::GridSize large{ 4, 5 };
        constexpr auto sizes = grid::GridCompositor::st_Column(small, large);
        static_assert(sizes[large] == grid::GridArea{ 0, 1, 4, 5 });

        // Два объявления с одним ключом неоднозначны, даже если содержимое разное.
        try {
            grid::GridCompositor::st_Compose(
                grid::GridCompositor::st_Primary(1, first),
                grid::GridCompositor::st_Right(1, column)
            );
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        try {
            row[Element{ 7 }];
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            grid::GridCompositor::st_Row(first, second, first);
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    void CheckGeometry() {
        using grid::GridArea;
        using grid::GridCompositor;
        using grid::GridRange;
        using peb::enums::GridAlignment;

        // Координаты могут быть отрицательными. Соприкасающиеся границы не пересекаются.
        constexpr GridArea anchor{ -3, -2, 6, 4 };
        constexpr auto right = GridCompositor::st_Right(anchor, { 2, 2 });
        static_assert(right == GridArea{ 3, -2, 2, 2 });
        static_assert(!GridCompositor::st_Intersects(anchor, right));
        static_assert(GridCompositor::st_Intersects(anchor, { 2, 1, 1, 1 }));
        static_assert(GridCompositor::st_Left(anchor, { 2, 2 }, GridAlignment::End, 1) == GridArea{ -6, 0, 2, 2 });
        static_assert(GridCompositor::st_Above(anchor, { 2, 1 }, GridAlignment::Center) == GridArea{ -1, -3, 2, 1 });
        static_assert(GridCompositor::st_Below(anchor, { 8, 1 }, GridAlignment::Center) == GridArea{ -4, 2, 8, 1 });
        static_assert(GridCompositor::st_Union({}, anchor) == anchor);
        static_assert(GridCompositor::st_Union(right, anchor) == GridArea{ -3, -2, 8, 4 });
        static_assert(GridCompositor::st_Rebase(right, anchor.Origin(), { 0, 0 }) == GridArea{ 6, 0, 2, 2 });

        // Один диапазон переносит и положение, и размер. Два включают промежуток.
        constexpr GridArea code{ 6, 0, 1, 3 };
        constexpr GridArea title{ 8, 0, 4, 3 };
        constexpr auto span = GridCompositor::st_Span(code.Horizontal(), title.Horizontal());
        static_assert(span == GridRange{ 6, 6 });
        static_assert(GridCompositor::st_Span(span, span) == span);
        static_assert(GridCompositor::st_FromRanges(span, anchor.Vertical()) == GridArea{ 6, -2, 6, 4 });

        // Некорректные диапазоны и переполнение должны отклоняться до изменения раскладки.
        try {
            GridCompositor::st_Span(title.Horizontal(), code.Horizontal());
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            GridCompositor::st_Right(anchor, { 0, 2 });
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            GridCompositor::st_Right({ (std::numeric_limits<int>::max)() - 1, 0, 1, 1 }, { 1, 1 });
            assert(false);
        } catch (const std::overflow_error&) {
        }
        try {
            GridCompositor::st_Span({ (std::numeric_limits<int>::min)(), 1 }, { 0, 1 });
            assert(false);
        } catch (const std::overflow_error&) {
        }
    }

    void CheckPlacement() {
        using Layout_t = grid::GridLayoutData<int, int>;
        using Entry_t = Layout_t::Entry_t;
        Layout_t data;
        grid::GridLayout layout{ data };
        const auto anchor = layout.Add(Entry_t{ .region = { .bounds = { -2, 1, 3, 1 } }, .key = 1 });
        assert(layout.Bounds(1) == anchor);
        assert(!layout.IsFree(anchor));

        // Промежуток между регионами можно занять отдельно.
        const std::array entries{
            Entry_t{ .region = { .bounds = { 5, 0, 1, 1 } }, .key = 2 },
            Entry_t{ .region = { .bounds = { 7, 0, 1, 1 } }, .key = 3 },
        };
        const auto placed = layout.Add(entries, grid::GridPlacement{ anchor, peb::enums::GridDirection::Below });
        assert((placed == grid::GridArea{ -2, 2, 3, 1 }));
        assert(layout.IsFree({ -1, 2, 1, 1 }));
        layout.Add(Entry_t{ .region = { .bounds = { -1, 2, 1, 1 } } });

        // При ошибке в последнем регионе первый тоже не должен попасть в раскладку.
        const auto previous = data.gridBounds;
        auto invalid = entries;
        invalid[0].key = 4;
        invalid[1].key = 5;
        invalid[1].region.bounds = anchor;
        try {
            layout.Add(invalid);
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(data.entries.size() == 4 && !data.Find(4));
            assert(data.gridBounds == previous && data.contentBounds == previous);
        }
        try {
            layout.Add(entries);
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(data.entries.size() == 4 && layout.Bounds(1) == anchor);
        }
    }

    void CheckFormBuilder() {
        static constexpr form::FormFieldLayoutDesc field{ .regionId = RegionId_t::FieldName };
        static constexpr grid::GridComposition<form::FormFieldLayoutDesc, 1> row{
            .regions = { grid::GridRegion<const form::FormFieldLayoutDesc*>{ .bounds = { 0, 0, 4, 2 }, .content = &field } },
        };
        constexpr workspace::FormLayoutSchema schema{
            grid::GridArea{ 0, 0, 4, 2 },
            grid::GridCompositor::st_Compose(
                grid::GridCompositor::st_Primary(GroupId_t::Form, row),
                grid::GridCompositor::st_Below(GroupId_t::FormEventPlace, row, row[field])
            )
        };
        constexpr std::array groups{ GroupId_t::Form };
        auto layout = workspace::FormBuilder::st_CreateLayout(schema, groups);
        assert(layout.entries.size() == 1 && layout.contentBounds == schema.formBounds);
        workspace::FormBuilder::st_AppendAnchoredGroup(schema, layout, GroupId_t::FormEventPlace);
        assert(layout.Find({ GroupId_t::FormEventPlace, RegionId_t::FieldName }));
    }

    void CheckTableBuilder() {
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        const auto data = std::make_shared<const Table_t>(Table_t::st_FromRows({ L"Code" }, { { L"001" } }));
        const peb::presentation::table::TableColumnLayoutDesc code{ .source = { .name = L"Code" } };
        const std::array columns{
            grid::GridRegion<const peb::presentation::table::TableColumnLayoutDesc*>{
                .bounds = { 3, 0, 7, 1 },
                .content = &code,
            },
        };
        const workspace::RegionKey regionKey{ GroupId_t::Form, RegionId_t::FieldName, 2 };
        const workspace::TableLayoutSchema schema{ regionKey, columns };
        const auto layout = workspace::TableBuilder::st_CreateLayout(schema, data);
        const auto* region = layout.Find(regionKey);
        assert(region && layout.entries.size() == 1);
        const auto& content = std::get<workspace::TableContent>(region->content);
        assert(content.data == data);
        assert((region->bounds.Horizontal() == grid::GridRange{ 3, 7 }));
    }

    void CheckTableStyles() {
        const auto table = unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            { L"position", L"unknown", L"rank", L"fullName", L"taxId" },
            {}
        );
        const auto geometry = peb::presentation::table::TableGeometry::st_Create(table);
        assert((geometry.columns == std::vector<grid::GridRange>{ { 0, 4 }, { 4, 2 }, { 6, 2 }, { 8, 4 }, { 12, 2 } }));
        assert(geometry.rows.empty() && geometry.headerHeight == 5);
    }

    workspace::FieldContent& GetField(const workspace::GridLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ groupId, regionId });
        assert(region);
        return *std::get<std::shared_ptr<workspace::FieldContent>>(region->content);
    }
}

namespace tests {
    // Один набор объединяет разные типы элементов с обычными числовыми ключами.
    static constexpr Element firstElement{
        7,
    };
    static constexpr Element secondElement{
        8,
    };
    static constexpr grid::GridSize buttonSize{
        2,
        1,
    };
    static constexpr auto composition = grid::GridCompositor::st_Compose(
        grid::GridCompositor::st_Primary(0, firstElement),
        grid::GridCompositor::st_Right(1, grid::GridCompositor::st_Column(firstElement, secondElement)),
        grid::GridCompositor::st_Above(2, buttonSize, grid::GridArea{ 1, 0, 2, 3 })
    );
    static_assert(composition.Primary().key == 0);
    static_assert(!composition.Primary().direction);
    static_assert(std::get<1>(composition.groups).gridComposition[secondElement].y == 3);
    static_assert(std::get<2>(composition.groups).anchor->x == 1);
    static_assert(std::get<2>(composition.groups).direction == peb::enums::GridDirection::Above);
}

int main() {
    tests::CheckComposition();
    tests::CheckGeometry();
    tests::CheckPlacement();
    tests::CheckFormBuilder();
    tests::CheckTableBuilder();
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
        assert(mode.formGroups.front() == GroupId_t::Form);
        assert(std::ranges::count(mode.formGroups, GroupId_t::FormBtnDocument) == 1);
        eventBuilder.SelectMode(mode.id);
        assert(eventBuilder.SelectedMode().id == mode.id);
        const auto& layout = eventBuilder.GetWorkspaceLayout().formLayout;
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

        // Число дополнительных строк определяется всеми вхождениями группы в режиме.
        const auto documents = std::ranges::count(mode.formGroups, GroupId_t::FormExDocument);
        const auto rows = std::ranges::count_if(layout.entries, [](const auto& entry) {
            return entry.key && entry.key->groupId == GroupId_t::FormExDocument && entry.key->id == RegionId_t::FieldDocumentType;
        });
        assert(rows == documents);
        for (const auto groupId : mode.formGroups) {
            if (groupId == GroupId_t::FormEventPlace) {
                assert(tests::GetField(layout, groupId, RegionId_t::FieldEventPlace).GetPlacement() == peb::enums::Placement::Left);
            }
            assert(std::ranges::any_of(layout.entries, [groupId](const auto& entry) {
                return entry.key && entry.key->groupId == groupId;
            }));
        }
    }

    // При добавлении документа уже введённые значения остаются в форме.
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    const auto& firstForm = eventBuilder.GetWorkspaceLayout().formLayout;
    const auto& firstCandidates = eventBuilder.GetWorkspaceLayout().candidatesTableLayout;
    assert(firstCandidates.entries.size() == 1);
    const auto& region = firstCandidates.entries.front().region;
    const auto& table = std::get<workspace::TableContent>(region.content);
    assert(table.data->ColumnCount() == 4 && table.data->RowCount() == 5);
    assert(table.data->RowAt(0)[1] == L"Кандидат 1");
    const auto& columns = table.geometry.columns;
    const auto fieldRange = [&](RegionId_t regionId) {
        return firstForm.Find({ GroupId_t::Form, regionId })->bounds.Horizontal();
    };
    assert(columns.size() == 4);
    assert(columns[0] == fieldRange(RegionId_t::FieldRank));
    assert(columns[1] == fieldRange(RegionId_t::FieldName));
    assert(columns[2] == fieldRange(RegionId_t::FieldTaxId));
    assert(columns[3] == grid::GridCompositor::st_Span(
        fieldRange(RegionId_t::FieldPositionCode),
        fieldRange(RegionId_t::FieldPositionTitle)
    ));
    assert(table.data->ColumnAt(3).Metadata() == L"Tr_Field_position_title");
    assert((table.geometry.rows == std::vector<grid::GridRange>{ { 5, 6 }, { 11, 6 }, { 17, 6 }, { 23, 6 }, { 29, 6 } }));
    assert(region.bounds.x == columns.front().offset && region.bounds.width == columns.back().End() - columns.front().offset);
    assert(region.bounds.height == 35);

    auto shifted = table;
    shifted.geometry.columns = { { -3, 1 }, { 0, 1 }, { 1, 1 }, { 2, 2 } };
    shifted.geometry.rows.back().offset += 2;
    assert((shifted.geometry.Bounds() == grid::GridArea{ -3, 0, 7, 37 }));
    assert((shifted.Bounds() == grid::GridArea{ -3, 0, 7, 37 }));
    shifted.geometry.columns[1].offset = -3;
    try {
        shifted.geometry.Bounds();
        assert(false);
    } catch (const std::invalid_argument&) {
    }
    auto invalid = table;
    assert(invalid.data == table.data);
    invalid.geometry.rows.pop_back();
    try {
        invalid.Bounds();
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(table.geometry.rows.size() == 5);
    }
    const auto* firstTable = firstCandidates.entries.data();
    const auto first = firstForm;
    assert(first.Find({ GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate }));
    assert(tests::GetField(first, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).GetPlacement() == peb::enums::Placement::Right);
    auto& nameField = tests::GetField(first, GroupId_t::Form, RegionId_t::FieldName);
    assert(nameField.GetPlacement() == peb::enums::Placement::Primary);
    assert(nameField.GetDesc().regionId == RegionId_t::FieldName);
    assert(std::wstring_view{ nameField.GetDesc().caption } == L"Tr_Field_person_fullName");
    assert(&nameField == &tests::GetField(eventBuilder.GetWorkspaceLayout().formLayout, GroupId_t::Form, RegionId_t::FieldName));
    const bool changed = nameField.SetValue(L"First");
    assert(changed);
    assert(!nameField.SetValue(L"First"));
    eventBuilder.AddDocument();
    assert(&eventBuilder.GetWorkspaceLayout().candidatesTableLayout == &firstCandidates);
    assert(eventBuilder.GetWorkspaceLayout().candidatesTableLayout.entries.data() == firstTable);
    const auto& expanded = eventBuilder.GetWorkspaceLayout().formLayout;
    assert(expanded.entries.size() == first.entries.size() + 3);
    assert(tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetPlacement() == peb::enums::Placement::Below);
    tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).SetValue(L"002");
    assert(tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue().empty());

    // Все поля следующего документа получают один номер экземпляра и смещаются вместе.
    eventBuilder.AddDocument();
    assert(expanded.entries.size() == first.entries.size() + 6);
    for (const auto id : { RegionId_t::FieldDocumentType, RegionId_t::FieldDocumentNumber, RegionId_t::FieldDocumentDate }) {
        const auto* previous = expanded.Find({ GroupId_t::FormExDocument, id, 0 });
        const auto* next = expanded.Find({ GroupId_t::FormExDocument, id, 1 });
        assert(previous && next);
        assert(next->bounds.Horizontal() == previous->bounds.Horizontal());
        assert(next->bounds.y == previous->bounds.Vertical().End());
        assert(std::get<std::shared_ptr<workspace::FieldContent>>(next->content)->GetValue().empty());
    }

    // Переключение меняет состав полей и сохраняет независимые значения.
    eventBuilder.SelectMode(peb::modes::departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetWorkspaceLayout().formLayout;
    assert(&departure != &firstForm);
    assert(&eventBuilder.GetWorkspaceLayout().candidatesTableLayout != &firstCandidates);
    assert(!departure.Find({ GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate }));
    assert(departure.Find({ GroupId_t::FormDepartureDate, RegionId_t::FieldDepartureDate }));
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).GetValue().empty());
    eventBuilder.SelectMode(peb::modes::arrival::st_FromTreatment);
    assert(&eventBuilder.GetWorkspaceLayout().formLayout == &firstForm);
    assert(&eventBuilder.GetWorkspaceLayout().candidatesTableLayout == &firstCandidates);
    assert(eventBuilder.GetWorkspaceLayout().candidatesTableLayout.entries.data() == firstTable);
    assert(tests::GetField(eventBuilder.GetWorkspaceLayout().formLayout, GroupId_t::Form, RegionId_t::FieldName).GetValue() == L"First");
    assert(tests::GetField(eventBuilder.GetWorkspaceLayout().formLayout, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetValue() == L"002");
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::modes::arrival::st_FromTreatment);
    }
}