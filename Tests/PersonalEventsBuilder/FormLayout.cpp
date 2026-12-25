#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Style/StyleResolver.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridCompositor.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/Composition.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridLayout.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Table/TableLayoutDesc.p.h"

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
namespace framework = peb::presentation::framework;
namespace content = peb::presentation::content;
namespace layout = peb::presentation::layout;
using peb::presentation::workspace::composition::Composition;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    struct Element : framework::grid::GridElement<Element> {
        int id;

        constexpr Element(int id) : id{ id } {
        }
    };
}

static_assert(tests::Element::sizing == framework::grid::GridSizing::Fixed);
static_assert(framework::grid::concepts::IsDynamicGridElement<const peb::presentation::table::TableLayoutDesc&>);
static_assert(!framework::grid::concepts::IsDynamicGridElement<framework::grid::GridSize>);

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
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
    constexpr auto custom = peb::presentation::framework::style::StyleResolver::st_Resolve(Element{ 7 });
    static_assert(custom.width == 4 && custom.height == 3);
    static_assert(peb::presentation::framework::style::StyleResolver::st_Resolve(Element{ 8 }).width == 1);

    namespace concepts {
        template<typename TElement>
        concept IsRowArgument = requires(TElement&& element) {
            framework::grid::GridCompositor::st_Row(std::forward<TElement>(element));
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
        constexpr auto row = framework::grid::GridCompositor::st_Row(first, second, third);
        constexpr auto column = framework::grid::GridCompositor::st_Column(first, second, third);
        static_assert(row[first] == framework::grid::GridArea{ 0, 0, 4, 3 });
        static_assert(row[third] == framework::grid::GridArea{ 5, 0, 4, 3 });
        static_assert(column[second] == framework::grid::GridArea{ 0, 3, 1, 3 });
        static_assert(column[third] == framework::grid::GridArea{ 0, 6, 4, 3 });

        // Привязки сохраняют промежутки, свободные элементы следуют за ближайшим правым краем.
        constexpr auto aligned = framework::grid::GridCompositor::st_Row(
            framework::grid::GridCompositor::st_Align(first, { -2, 2 }),
            second,
            framework::grid::GridCompositor::st_Align(third, { 3, 2 })
        );
        static_assert(aligned[first] == framework::grid::GridArea{ -2, 0, 2, 3 });
        static_assert(aligned[second] == framework::grid::GridArea{ 0, 0, 1, 3 });
        static_assert(aligned[third] == framework::grid::GridArea{ 3, 0, 2, 3 });
        constexpr auto vertical = framework::grid::GridCompositor::st_Column(
            first,
            framework::grid::GridCompositor::st_Align(second, { 4, 2 })
        );
        static_assert(vertical[second] == framework::grid::GridArea{ 0, 4, 1, 2 });
        try {
            framework::grid::GridCompositor::st_Row(first, framework::grid::GridCompositor::st_Align(second, { 3, 2 }));
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        // Явные размеры можно компоновать без специализации стилей.
        static constexpr framework::grid::GridSize small{ 2, 1 };
        static constexpr framework::grid::GridSize large{ 4, 5 };
        constexpr auto sizes = framework::grid::GridCompositor::st_Column(small, large);
        static_assert(sizes[large] == framework::grid::GridArea{ 0, 1, 4, 5 });

        // Два объявления с одним ключом неоднозначны, даже если содержимое разное.
        try {
            framework::grid::GridCompositor::st_Compose(
                framework::grid::GridCompositor::st_Primary(1, first),
                framework::grid::GridCompositor::st_Right(1, column)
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
            framework::grid::GridCompositor::st_Row(first, second, first);
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    void CheckGeometry() {
        using framework::grid::GridArea;
        using framework::grid::GridCompositor;
        using framework::grid::GridRange;
        using framework::enums::GridAlignment;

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
        using Layout_t = framework::grid::GridLayoutData<int, int>;
        using Entry_t = Layout_t::Entry_t;
        Layout_t data;
        framework::grid::GridLayout layout{ data };
        const auto anchor = layout.Add(Entry_t{ .region = { .bounds = { -2, 1, 3, 1 } }, .key = 1 });
        assert(layout.Bounds(1) == anchor);
        assert(!layout.IsFree(anchor));

        // Промежуток между регионами можно занять отдельно.
        const std::array entries{
            Entry_t{ .region = { .bounds = { 5, 0, 1, 1 } }, .key = 2 },
            Entry_t{ .region = { .bounds = { 7, 0, 1, 1 } }, .key = 3 },
        };
        const auto placed = layout.Add(entries, framework::grid::GridPlacement{ anchor, framework::enums::GridDirection::Below });
        assert((placed == framework::grid::GridArea{ -2, 2, 3, 1 }));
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

    void CheckFormLayout() {
        static constexpr form::FormFieldLayoutDesc field{ .regionId = RegionId_t::FieldName };
        static constexpr framework::grid::GridRegionComposition<form::FormFieldLayoutDesc, 1> row{
            .regions = { framework::grid::GridRegion<const form::FormFieldLayoutDesc*>{ .bounds = { 0, 0, 4, 2 }, .content = &field } },
        };
        constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            framework::grid::GridCompositor::st_Primary(GroupId_t::Form, row),
            framework::grid::GridCompositor::st_Below(GroupId_t::FormEventPlace, row, row[field])
        );
        constexpr std::array groups{ GroupId_t::Form };
        auto layout = layout::GroupLayout::st_Create(composition, groups);
        assert(layout.GetLayoutData().entries.size() == 1 && layout.GetLayoutData().contentBounds == row[field]);
        const auto first = layout.AppendGroup(GroupId_t::FormEventPlace);
        const auto second = layout.AppendGroup(GroupId_t::FormEventPlace);
        layout.Arrange();
        const layout::RegionKey key{ second, RegionId_t::FieldName };
        auto& value = layout.GetContent<content::FieldContent>(key);
        value.SetValue(L"Saved");
        layout.SetVisible(second, false);
        assert(!layout.GetGroup(second).isVisible);
        layout.Arrange();
        assert(!layout.GetLayoutData().Find(key));
        layout.SetVisible(second, true);
        layout.SetEnabled(second, false);
        layout.RemoveGroup(first);
        layout.Arrange();
        assert(!layout.GetLayoutData().Find(key)->presentation.isEnabled);
        assert(layout.GetLayoutData().Find(key)->bounds.y == 2);
        assert(layout.GetContent<content::FieldContent>(key).GetValue() == L"Saved");
        assert(&layout.GetContent<content::FieldContent>(key) == &value);
        layout.RemoveGroup(second);
        const auto third = layout.AppendGroup(GroupId_t::FormEventPlace);
        assert(third.occurrence > second.occurrence);
        layout.SetVisible({ GroupId_t::Form }, false);
        layout.Arrange();
        assert(layout.GetLayoutData().entries.empty());
        layout.SetVisible({ GroupId_t::Form }, true);
        layout.Arrange();
        assert(layout.GetLayoutData().entries.size() == 2);
    }

    void CheckMixedLayout() {
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        static constexpr peb::presentation::table::TableColumnLayoutDesc code{ .source = { .name = L"Code" } };
        static constexpr std::array columns{
            framework::grid::GridRegion<const peb::presentation::table::TableColumnLayoutDesc*>{
                .bounds = { 3, 0, 7, 1 },
                .content = &code,
            },
        };
        static constexpr peb::presentation::table::TableLayoutDesc table{
            .regionId = RegionId_t::CandidatesTable,
            .columns = columns,
            .style = Composition::tableStyle,
        };
        static constexpr form::FormFieldLayoutDesc field{ .regionId = RegionId_t::FieldName };
        constexpr framework::grid::GridRegionComposition<form::FormFieldLayoutDesc, 1> row{
            .regions = { framework::grid::GridRegion<const form::FormFieldLayoutDesc*>{ .bounds = { 0, 0, 4, 2 }, .content = &field } },
        };
        constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            framework::grid::GridCompositor::st_Primary(GroupId_t::Candidates, table),
            framework::grid::GridCompositor::st_Below(GroupId_t::Form, row),
            framework::grid::GridCompositor::st_Right(GroupId_t::FormEventPlace, table)
        );
        constexpr std::array groups{ GroupId_t::Candidates, GroupId_t::Form, GroupId_t::FormEventPlace };
        auto layout = layout::GroupLayout::st_Create(composition, groups);
        const layout::RegionKey tableKey{ { GroupId_t::Candidates }, RegionId_t::CandidatesTable };
        const layout::RegionKey fieldKey{ { GroupId_t::Form }, RegionId_t::FieldName };
        auto& editor = layout.GetContent<content::FieldContent>(fieldKey);
        editor.SetValue(L"Saved");
        auto& content = layout.GetContent<content::TableContent>(tableKey);
        assert(content.data->RowCount() == 0);
        const auto original = layout.GetLayoutData();
        for (std::size_t count : { 3, 1, 0 }) {
            content.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows(
                { L"Code" },
                std::vector<Table_t::Row_t>(count, { L"001" })
            )));
            layout.Arrange();
            const auto& data = layout.GetLayoutData();
            assert(data.entries.size() == 3);
            assert((data.Find(tableKey)->bounds.Horizontal() == framework::grid::GridRange{ 3, 7 }));
            assert(data.Find(fieldKey)->bounds.y == 5 + 6 * count);
            assert(data.Find({ { GroupId_t::FormEventPlace }, RegionId_t::CandidatesTable })->bounds.height == 5);
            assert(&layout.GetContent<content::FieldContent>(fieldKey) == &editor && editor.GetValue() == L"Saved");
            assert(std::get<content::TableContent>(original.Find(tableKey)->content).data->RowCount() == 0);
        }
        try {
            content.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows({ L"A", L"B" }, {})));
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(content.data->ColumnCount() == 1);
        }
    }

    void CheckTableStyles() {
        const auto table = unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            { L"position", L"unknown", L"rank", L"fullName", L"taxId" },
            {}
        );
        const auto geometry = peb::presentation::table::TableGeometry::st_Create(table, Composition::tableStyle);
        assert((geometry.columns == std::vector<framework::grid::GridRange>{ { 0, 4 }, { 4, 2 }, { 6, 2 }, { 8, 4 }, { 12, 2 } }));
        assert(geometry.rows.empty() && geometry.headerHeight == 5);

        // При повторном расчёте используется правило конкретной таблицы.
        constexpr peb::presentation::table::TableStyle customStyle{
            .header = { .height = 3 },
            .row = [](const unitoffice::excel::core::Row& row) {
                return framework::style::Style{ .height = row.index == 0 ? 7 : 2 };
            },
            .column = [](const peb::presentation::table::TableColumnLayoutDesc&) {
                return framework::style::Style{ .width = 9 };
            },
        };
        auto custom = peb::presentation::table::TableGeometry::st_Create(table, customStyle);
        assert(custom.columns.front().size == 9);
        custom.RecalculateRows(3);
        assert((custom.rows == std::vector<framework::grid::GridRange>{ { 3, 7 }, { 10, 2 }, { 12, 2 } }));
        custom.RecalculateRows(1);
        assert((custom.rows == std::vector<framework::grid::GridRange>{ { 3, 7 } }));
    }

    content::FieldContent& GetField(const layout::GridLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ { groupId }, regionId });
        assert(region);
        return *std::get<std::shared_ptr<content::FieldContent>>(region->content);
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
    static constexpr framework::grid::GridSize buttonSize{
        2,
        1,
    };
    static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
        framework::grid::GridCompositor::st_Primary(0, firstElement),
        framework::grid::GridCompositor::st_Right(1, framework::grid::GridCompositor::st_Column(firstElement, secondElement)),
        framework::grid::GridCompositor::st_Above(2, buttonSize, framework::grid::GridArea{ 1, 0, 2, 3 })
    );
    static_assert(composition.Primary().key == 0);
    static_assert(!composition.Primary().direction);
    static_assert(std::get<1>(composition.groups).gridRegionComposition[secondElement].y == 3);
    static_assert(std::get<2>(composition.groups).anchor->x == 1);
    static_assert(std::get<2>(composition.groups).direction == framework::enums::GridDirection::Above);
}

int main() {
    tests::CheckComposition();
    tests::CheckGeometry();
    tests::CheckPlacement();
    tests::CheckFormLayout();
    tests::CheckMixedLayout();
    tests::CheckTableStyles();

    // Повторная запись не меняет поле, а запись нового значения запрещена в режиме чтения.
    constexpr form::FormFieldLayoutDesc fieldDesc{
        .regionId = RegionId_t::FieldName,
        .caption = L"Tr_Field_person_fullName",
        .isReadOnly = true,
    };
    content::FieldContent readOnlyField{ fieldDesc, peb::enums::Placement::Primary };
    assert(readOnlyField.GetDesc().isReadOnly);
    assert(!readOnlyField.SetValue(L""));
    try {
        readOnlyField.SetValue(L"Changed");
        assert(false);
    } catch (const std::logic_error&) {
        assert(readOnlyField.GetValue().empty());
    }

    peb::EventBuilder eventBuilder;
    assert(eventBuilder.SelectedMode().id == peb::Modes::StatusChange::st_TreatmentToMedicalLeave);
    assert(!eventBuilder.Catalog().Modes().empty());

    // Во всех режимах проверяем наличие основной строки и заданных групп.
    for (const auto& mode : eventBuilder.Catalog().Modes()) {
        assert(mode.formGroups.front() == GroupId_t::Form);
        assert(std::ranges::count(mode.formGroups, GroupId_t::FormBtnDocument) == 1);
        eventBuilder.SelectMode(mode.id);
        assert(eventBuilder.SelectedMode().id == mode.id);
        const auto& layout = eventBuilder.GetWorkspace().GetLayoutData().formLayout;
        const auto* rankRegion = layout.Find({ { GroupId_t::Form }, RegionId_t::FieldRank });
        const auto* nameRegion = layout.Find({ { GroupId_t::Form }, RegionId_t::FieldName });
        assert(rankRegion && nameRegion);
        assert(nameRegion->bounds.x == rankRegion->bounds.x + rankRegion->bounds.width);

        // Кнопка добавления документа должна стоять над полем типа документа.
        const auto* document = layout.Find({ { GroupId_t::Form }, RegionId_t::FieldDocumentType });
        const auto* button = layout.Find({ { GroupId_t::FormBtnDocument }, RegionId_t::FieldBtnAddDocument });
        assert(document && button);
        assert(std::get<content::ButtonContent>(button->content).id == RegionId_t::FieldBtnAddDocument);
        assert(button->bounds.width == 1 && button->bounds.height == 1);
        assert(button->bounds.x == document->bounds.x);
        assert(button->bounds.y + button->bounds.height == document->bounds.y);

        // Число дополнительных строк определяется всеми вхождениями группы в режиме.
        const auto documents = std::ranges::count(mode.formGroups, GroupId_t::FormExDocument);
        const auto rows = std::ranges::count_if(layout.entries, [](const auto& entry) {
            return entry.key && entry.key->groupKey.groupId == GroupId_t::FormExDocument && entry.key->regionId == RegionId_t::FieldDocumentType;
        });
        assert(rows == documents);
        for (const auto groupId : mode.formGroups) {
            if (groupId == GroupId_t::FormEventPlace) {
                assert(tests::GetField(layout, groupId, RegionId_t::FieldEventPlace).GetPlacement() == peb::enums::Placement::Left);
            }
            assert(std::ranges::any_of(layout.entries, [groupId](const auto& entry) {
                return entry.key && entry.key->groupKey.groupId == groupId;
            }));
        }
    }

    // При добавлении документа уже введённые значения остаются в форме.
    eventBuilder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
    auto& workspace = eventBuilder.GetWorkspace();
    const auto& firstForm = workspace.GetLayoutData().formLayout;
    assert(&std::as_const(eventBuilder).GetWorkspace().GetLayoutData().formLayout == &firstForm);
    using Table_t = unitoffice::excel::core::Table<std::wstring>;
    const auto& empty = workspace.GetLayoutData().candidatesTableLayout;
    assert(empty.entries.front().region.bounds.height == 5);
    std::vector<Table_t::Row_t> rows(5, Table_t::Row_t(4));
    rows.front()[1] = L"Кандидат 1";
    workspace.UpdateCandidates(std::make_shared<const Table_t>(Table_t::st_FromRows(
        { L"Rank", L"Name", L"TaxId", L"Position" },
        std::move(rows)
    )));
    const auto& firstCandidates = workspace.GetLayoutData().candidatesTableLayout;
    assert(firstCandidates.entries.size() == 1);
    const auto& region = firstCandidates.entries.front().region;
    const auto& table = std::get<content::TableContent>(region.content);
    assert(table.data->ColumnCount() == 4 && table.data->RowCount() == 5);
    assert(table.data->RowAt(0)[1] == L"Кандидат 1");
    const auto& columns = table.geometry.columns;
    const auto fieldRange = [&](RegionId_t regionId) {
        return firstForm.Find({ { GroupId_t::Form }, regionId })->bounds.Horizontal();
    };
    assert(columns.size() == 4);
    assert(columns[0] == fieldRange(RegionId_t::FieldRank));
    assert(columns[1] == fieldRange(RegionId_t::FieldName));
    assert(columns[2] == fieldRange(RegionId_t::FieldTaxId));
    assert(columns[3] == framework::grid::GridCompositor::st_Span(
        fieldRange(RegionId_t::FieldPositionCode),
        fieldRange(RegionId_t::FieldPositionTitle)
    ));
    assert(table.captions.at(3) == L"Tr_Field_position_title");
    assert(table.data->ColumnAt(3).Metadata() == L"Position");
    assert((table.geometry.rows == std::vector<framework::grid::GridRange>{ { 5, 6 }, { 11, 6 }, { 17, 6 }, { 23, 6 }, { 29, 6 } }));
    assert(region.bounds.x == columns.front().offset && region.bounds.width == columns.back().End() - columns.front().offset);
    assert(region.bounds.height == 35);

    auto shifted = table;
    shifted.geometry.columns = { { -3, 1 }, { 0, 1 }, { 1, 1 }, { 2, 2 } };
    shifted.geometry.rows.back().offset += 2;
    assert((shifted.geometry.Bounds() == framework::grid::GridArea{ -3, 0, 7, 37 }));
    assert((shifted.Bounds() == framework::grid::GridArea{ -3, 0, 7, 37 }));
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
    assert(first.Find({ { GroupId_t::FormArrivalDate }, RegionId_t::FieldArrivalDate }));
    assert(tests::GetField(first, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).GetPlacement() == peb::enums::Placement::Right);
    auto& nameField = tests::GetField(first, GroupId_t::Form, RegionId_t::FieldName);
    assert(nameField.GetPlacement() == peb::enums::Placement::Primary);
    assert(nameField.GetDesc().regionId == RegionId_t::FieldName);
    assert(std::wstring_view{ nameField.GetDesc().caption } == L"Tr_Field_person_fullName");
    assert(&nameField == &tests::GetField(workspace.GetLayoutData().formLayout, GroupId_t::Form, RegionId_t::FieldName));
    const bool changed = nameField.SetValue(L"First");
    assert(changed);
    assert(!nameField.SetValue(L"First"));
    workspace.AddDocument();
    assert(&workspace.GetLayoutData().candidatesTableLayout == &firstCandidates);
    assert(workspace.GetLayoutData().candidatesTableLayout.entries.data() == firstTable);
    const auto& expanded = workspace.GetLayoutData().formLayout;
    assert(expanded.entries.size() == first.entries.size() + 3);
    assert(tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).GetPlacement() == peb::enums::Placement::Below);
    tests::GetField(expanded, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber).SetValue(L"002");
    assert(tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue().empty());

    // Все поля следующего документа получают один номер экземпляра и смещаются вместе.
    workspace.AddDocument();
    assert(expanded.entries.size() == first.entries.size() + 6);
    for (const auto id : { RegionId_t::FieldDocumentType, RegionId_t::FieldDocumentNumber, RegionId_t::FieldDocumentDate }) {
        const auto* previous = expanded.Find({ { GroupId_t::FormExDocument, 0 }, id });
        const auto* next = expanded.Find({ { GroupId_t::FormExDocument, 1 }, id });
        assert(previous && next);
        assert(next->bounds.Horizontal() == previous->bounds.Horizontal());
        assert(next->bounds.y == previous->bounds.Vertical().End());
        assert(std::get<std::shared_ptr<content::FieldContent>>(next->content)->GetValue().empty());
    }

    // В основной строке и расширении совпадают идентификаторы полей документа.
    tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).SetValue(L"001");
    tests::GetField(expanded, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).SetValue(L"10.05");
    eventBuilder.SelectMode(peb::Modes::Departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetWorkspace().GetLayoutData().formLayout;
    assert(eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout.entries.front().region.bounds.height == 5);
    assert(!departure.Find({ { GroupId_t::FormArrivalDate }, RegionId_t::FieldArrivalDate }));
    assert(departure.Find({ { GroupId_t::FormDepartureDate }, RegionId_t::FieldDepartureDate }));
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).GetValue() == L"First");
    assert(tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue() == L"001");
    tests::GetField(departure, GroupId_t::FormEventPlace, RegionId_t::FieldEventPlace).SetValue(L"Kyiv");
    tests::GetField(departure, GroupId_t::Form, RegionId_t::FieldName).SetValue(L"");

    // Возвращаемся без добавленных строк. Очищенное имя остаётся пустым.
    eventBuilder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
    const auto& restored = eventBuilder.GetWorkspace().GetLayoutData().formLayout;
    assert(restored.entries.size() == first.entries.size());
    assert(!restored.Find({ { GroupId_t::FormExDocument }, RegionId_t::FieldDocumentNumber }));
    assert(tests::GetField(restored, GroupId_t::Form, RegionId_t::FieldName).GetValue().empty());
    assert(tests::GetField(restored, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).GetValue() == L"10.05");
    assert(eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout.entries.front().region.bounds.height == 5);

    // Предусмотренная режимом строка каждый раз создаётся пустой.
    for (int visit = 0; visit < 2; ++visit) {
        eventBuilder.SelectMode(peb::Modes::Departure::st_ToMedicalLeave);
        const auto& medical = eventBuilder.GetWorkspace().GetLayoutData().formLayout;
        assert(tests::GetField(medical, GroupId_t::FormEventPlace, RegionId_t::FieldEventPlace).GetValue() == L"Kyiv");
        assert(tests::GetField(medical, GroupId_t::Form, RegionId_t::FieldDocumentNumber).GetValue() == L"001");
        auto& extra = tests::GetField(medical, GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber);
        assert(extra.GetValue().empty());
        extra.SetValue(L"003");
        eventBuilder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
    }
    try {
        eventBuilder.SelectMode({ L"missing" });
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(eventBuilder.SelectedMode().id == peb::Modes::Arrival::st_FromTreatment);
    }
}