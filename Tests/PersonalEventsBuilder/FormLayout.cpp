#include <UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h>
#include <UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h>

#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/CandidatesTableComposition.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Presentation/Table/TableLayoutDesc.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Framework/Grid/Layout/GridLayout.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Events/FromTreatmentBuilder.p.h"
#include "../../Sources/PersonalEventsBuilder.Core/Data/Declensions.p.h"

#include "TestResources.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <optional>
#include <cassert>
#include <cstdio>
#include <utility>
#include <limits>
#include <memory>
#include <vector>
#include <array>
#include <tuple>

namespace peb = unitoffice::personaleventsbuilder::core;
namespace form = peb::presentation::form;
namespace framework = peb::framework;
namespace content = peb::presentation::content;
namespace layout = peb::presentation::layout;
namespace composition = peb::presentation::workspace::composition;
using Grid_t = framework::grid::GridCompositor;
using RegionId_t = peb::enums::RegionId;
using GroupId_t = peb::enums::GroupId;

namespace tests {
    struct InvalidGridItemDesc {
        using GridItemTag_crtp_t = int;
    };

    static_assert(framework::grid::elements::concepts::IsGridItemDesc<form::FormFieldLayoutDesc<>>);
    static_assert(framework::grid::elements::concepts::IsGridItemDesc<peb::presentation::table::TableColumnLayoutDesc<>>);
    static_assert(!framework::grid::elements::concepts::IsGridItemDesc<framework::grid::geometry::GridSize>);
    static_assert(!framework::grid::elements::concepts::IsGridItemDesc<InvalidGridItemDesc>);

    struct Element : framework::grid::elements::GridElement<Element> {
        int id;

        constexpr Element(int id)
            : id{ id } {
        }
    };
}

static_assert(tests::Element::sizing == framework::grid::elements::GridSizing::Fixed);
static_assert(framework::grid::elements::concepts::IsDynamicGridElement<decltype(composition::CandidatesTableComposition::candidates)&>);
static_assert(!framework::grid::elements::concepts::IsDynamicGridElement<framework::grid::geometry::GridSize>);

namespace tests {
    namespace concepts {
        template<typename TElement>
        concept IsRowArgument = requires(TElement&& element) {
            framework::grid::GridCompositor::st_HorizontalStack(std::forward<TElement>(element));
        };
    } // namespace concepts

    static_assert(content::concepts::IsMeasurableContent<content::TableContent>);
    static_assert(!content::concepts::IsMeasurableContent<content::FieldContent>);
    static_assert(!content::concepts::IsMeasurableContent<content::ButtonContent>);

    static_assert(concepts::IsRowArgument<framework::grid::elements::GridBinding<Element>>);
    static_assert(!concepts::IsRowArgument<const framework::grid::geometry::GridSize&>);
    static_assert(!concepts::IsRowArgument<framework::grid::elements::GridBinding<framework::grid::geometry::GridSize>>);
    static_assert(!concepts::IsRowArgument<const Element&>);
    static_assert(!concepts::IsRowArgument<Element>);
    static_assert(!concepts::IsRowArgument<const int&>);
    static_assert(!concepts::IsRowArgument<const unitoffice::excel::core::Column&>);

    void CheckComposition() {
        // Равные по значению декларации различаются по адресу.
        static constexpr Element first{ 7 };
        static constexpr Element second{ 8 };
        static constexpr Element third{ 7 };
        constexpr auto row = framework::grid::GridCompositor::st_HorizontalStack(first.Size(4, 3), second.Size(1, 3), third.Size(4, 3));
        constexpr auto column = framework::grid::GridCompositor::st_VerticalStack(first.Size(4, 3), second.Size(1, 3), third.Size(4, 3));
        static_assert(row.GetArea(first) == framework::grid::geometry::GridArea{ 0, 0, 4, 3 });
        static_assert(row.GetArea(third) == framework::grid::geometry::GridArea{ 5, 0, 4, 3 });
        static_assert(column.GetArea(second) == framework::grid::geometry::GridArea{ 0, 3, 1, 3 });
        static_assert(column.GetArea(third) == framework::grid::geometry::GridArea{ 0, 6, 4, 3 });

        // Привязки сохраняют промежутки, свободные элементы следуют за ближайшим правым краем.
        constexpr auto aligned = framework::grid::GridCompositor::st_HorizontalStack(
            first.Height(3).AlignHorizontallyTo({ -2, 2 }),
            second.Size(1, 3),
            third.Height(3).AlignHorizontallyTo({ 3, 2 })
        );
        static_assert(aligned.GetArea(first) == framework::grid::geometry::GridArea{ -2, 0, 2, 3 });
        static_assert(aligned.GetArea(second) == framework::grid::geometry::GridArea{ 0, 0, 1, 3 });
        static_assert(aligned.GetArea(third) == framework::grid::geometry::GridArea{ 3, 0, 2, 3 });
        constexpr auto vertical = framework::grid::GridCompositor::st_VerticalStack(
            first.Size(4, 3),
            second.Width(1).AlignVerticallyTo({ 4, 2 })
        );
        static_assert(aligned.GetHorizontalSpan(first, third) == framework::grid::geometry::GridRange{ -2, 7 });
        static_assert(vertical.GetVerticalSpan(first, second) == framework::grid::geometry::GridRange{ 0, 6 });
        static_assert(vertical.GetVerticalRange(second) == framework::grid::geometry::GridRange{ 4, 2 });
        static_assert(vertical.GetArea(second) == framework::grid::geometry::GridArea{ 0, 4, 1, 2 });
        try {
            framework::grid::GridCompositor::st_HorizontalStack(first.Size(4, 3), second.Height(3).AlignHorizontallyTo({ 3, 2 }));
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        // Для каждой оси требуется ровно один размер или диапазон.
        try {
            framework::grid::GridCompositor::st_HorizontalStack(first.Height(2));
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            first.Size(2, 3).AlignHorizontallyTo({ 1, 2 });
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            framework::grid::GridCompositor::st_HorizontalStack(first.Size(0, 3));
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        // Два объявления с одним ключом неоднозначны, даже если содержимое разное.
        try {
            framework::grid::GridCompositor::st_Compose(
                framework::grid::GridCompositor::st_Primary(1, first.Size(4, 3)),
                framework::grid::GridCompositor::st_Right(1, column)
            );
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        try {
            row.GetArea(Element{ 7 });
            assert(false);
        } catch (const std::invalid_argument&) {
        }
        try {
            framework::grid::GridCompositor::st_HorizontalStack(first.Size(4, 3), second.Size(1, 3), first.Size(1, 1));
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    void CheckGeometry() {
        using GridArea = framework::grid::geometry::GridArea;
        using GridCompositor = framework::grid::GridCompositor;
        using GridRange = framework::grid::geometry::GridRange;
        using GridAlignment = framework::grid::enums::GridAlignment;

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
        constexpr auto span = GridCompositor::st_Span(code.HorizontalRange(), title.HorizontalRange());
        static_assert(span == GridRange{ 6, 6 });
        static_assert(GridCompositor::st_Span(span, span) == span);
        static_assert(GridCompositor::st_FromRanges(span, anchor.VerticalRange()) == GridArea{ 6, -2, 6, 4 });

        // Некорректные диапазоны и переполнение должны отклоняться до изменения раскладки.
        try {
            GridCompositor::st_Span(title.HorizontalRange(), code.HorizontalRange());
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

    void CheckRectangles() {
        using Compositor_t = framework::grid::GridCompositor;
        using Layout_t = framework::grid::layout::GridLayoutData<int, int>;
        using Entry_t = Layout_t::Entry_t;
        static constexpr Element a{ 1 }, b{ 2 }, c{ 3 }, d{ 4 };
        constexpr auto primary = Compositor_t::st_HorizontalStack(
            a.Size(3, 2),
            b.Size(5, 3),
            c.Size(4, 3)
        );
        constexpr auto secondary = Compositor_t::st_HorizontalStack(
            d.Height(2).AlignHorizontallyTo(primary.GetHorizontalRange(b))
        );
        constexpr auto groups = Compositor_t::st_Compose(
            Compositor_t::st_Primary(0, primary),
            Compositor_t::st_Below(1, secondary, primary.GetArea(b))
        );
        static_assert(secondary.GetArea(d) == framework::grid::geometry::GridArea{ 3, 0, 5, 2 });
        static_assert(Compositor_t::st_HorizontalStack(b.Size(7, 1)).GetArea(b).width == 7);
        static_assert(Compositor_t::st_HorizontalStack(d.Height(2).AlignHorizontallyTo(primary.GetArea(b))).GetArea(d) == secondary.GetArea(d));
        static_assert(framework::grid::composition::concepts::IsGridComposition<decltype(primary)>);
        static_assert(!framework::grid::composition::concepts::IsGridComposition<decltype(groups)>);
        static_assert(primary.GetArea(b).width == 5);

        // После переноса группы смещение B должно учитываться один раз.
        Layout_t data;
        framework::grid::layout::GridLayout layout{ data };
        const auto& stack = groups.Primary().composition;
        const auto geometry = stack.Create();
        stack.VisitElements([&](const auto& element) {
            layout.Add(Entry_t{ .region = { .bounds = geometry.GetArea(element) }, .key = element.id });
        });
        const auto& below = std::get<1>(groups.groups);
        const auto placed = layout.Add(
            Entry_t{ .region = { .bounds = below.composition.GetArea(d) }, .key = d.id },
            framework::grid::layout::GridPlacement{ *below.anchor, *below.direction }
        );
        assert((placed == framework::grid::geometry::GridArea{ 3, 3, 5, 2 }));
    }

    void CheckPlacement() {
        using Layout_t = framework::grid::layout::GridLayoutData<int, int>;
        using Entry_t = Layout_t::Entry_t;
        Layout_t data;
        framework::grid::layout::GridLayout layout{ data };
        const auto anchor = layout.Add(Entry_t{ .region = { .bounds = { -2, 1, 3, 1 } }, .key = 1 });
        assert(layout.Bounds(1) == anchor);
        assert(!layout.IsFree(anchor));

        // Промежуток между регионами можно занять отдельно.
        const std::array entries{
            Entry_t{ .region = { .bounds = { 5, 0, 1, 1 } }, .key = 2 },
            Entry_t{ .region = { .bounds = { 7, 0, 1, 1 } }, .key = 3 },
        };
        const auto placed = layout.Add(entries, framework::grid::layout::GridPlacement{ anchor, framework::grid::enums::GridDirection::Below });
        assert((placed == framework::grid::geometry::GridArea{ -2, 2, 3, 1 }));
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
        static constexpr auto field = peb::definitions::Composition::Form_t::Fields::name;
        static constexpr auto row = framework::grid::GridCompositor::st_HorizontalStack(field.Size(4, 2));
        constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            framework::grid::GridCompositor::st_Primary(GroupId_t::Form, row),
            framework::grid::GridCompositor::st_Below(GroupId_t::FormEventPlace, row, row.GetArea(field))
        );
        constexpr std::array groups{ GroupId_t::Form };
        auto layout = layout::GroupLayout::st_Create(composition, groups);
        assert(layout.GetLayoutData().entries.size() == 1 && layout.GetLayoutData().contentBounds == row.GetArea(field));
        const auto first = layout.AppendGroup(GroupId_t::FormEventPlace);
        const auto second = layout.AppendGroup(GroupId_t::FormEventPlace);
        layout.Arrange();
        const layout::RegionKey key{ second, RegionId_t::FieldName };
        auto& value = layout.GetContent<content::FieldContent>(key);
        value.Bind(std::make_shared<peb::data::EventDraft>());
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

    void CheckDeclaredColumns() {
        using Column_t = peb::presentation::table::TableColumnLayoutDesc<>;
        using Table_t = content::TableContent::Table_t;
        static constexpr Grid_t::Item_t extra = Column_t{};
        static constexpr Grid_t::Item_t comment = Column_t{
            .name = L"Column1",
            .caption = L"Comment",
        };
        static constexpr Grid_t::Item_t indexed = peb::presentation::table::TableColumnLayoutDesc{
            .name = L"Copy",
            .value = unitoffice::excel::core::Columns::At(1),
        };
        static constexpr auto grid = Grid_t::st_Grid(
            Grid_t::st_Columns(extra.Width(1), comment.Width(2), indexed.Width(3), extra.Width(1)),
            composition::CandidatesTableComposition::rows
        );
        static constexpr peb::presentation::table::TableLayoutDesc desc{ RegionId_t::CandidatesTable, grid };
        auto table = desc.CreateContent();
        assert(table.GetData()->ColumnCount() == 4 && table.GetData()->RowCount() == 0);
        assert(table.GetData()->ColumnAt(0).Metadata() == L"Column2");
        assert(table.GetData()->ColumnAt(3).Metadata() == L"Column3");
        assert(table.GetCaptions().at(1) == L"Comment");
        const auto source = std::make_shared<const Table_t>(Table_t::st_FromRows(
            { L"Column1", L"B" },
            { { L"Original", L"Value" } }
        ));
        table.SetData(source);
        assert(table.GetData()->RowAt(0)[1].empty());
        assert(table.GetData()->RowAt(0)[2] == L"Value");
        assert(table.GetData()->ColumnAt(2).Metadata() == L"Copy");
        static_assert(std::is_same_v<decltype(table.GetData()->RowAt(0)[0]), const std::wstring&>);
        static_assert(std::is_same_v<decltype(*table.GetData()->ColumnAt(0).begin()), const std::wstring&>);
        {
            auto updated = *table.GetData();
            const unitoffice::excel::core::Column column{ .name = L"Column1" };
            const unitoffice::excel::core::Row row{ 0 };
            updated[row][column] = L"Edited";
            assert(&updated[column][row] == &updated.RowAt(0)[1]);
            auto found = updated.FindColumn([](const auto& name) { return name == L"Column1"; });
            assert(found && &*found->begin() == &updated.ColumnAt(1)[0]);
            std::span<std::wstring> cells = updated.RowAt(0);
            cells[3] = L"Another";
            assert(updated.ColumnAt(3)[0] == L"Another");
            assert(updated.RowAt(0)[1] == L"Edited");
        }
        assert(source->RowAt(0)[0] == L"Original");
        assert(table.GetData()->RowAt(0)[1].empty());
    }

    void CheckMixedLayout() {
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        static constexpr Grid_t::Item_t code = peb::presentation::table::TableColumnLayoutDesc{ .value = unitoffice::excel::core::Column{ .name = L"Code" } };
        static constexpr auto grid = Grid_t::st_Grid(
            Grid_t::st_Columns(code.AlignHorizontallyTo({ 3, 7 })),
            composition::CandidatesTableComposition::rows
        );
        static constexpr peb::presentation::table::TableLayoutDesc table{
            RegionId_t::CandidatesTable,
            grid,
        };
        static constexpr auto field = peb::definitions::Composition::Form_t::Fields::name;
        constexpr auto row = framework::grid::GridCompositor::st_HorizontalStack(field.Size(4, 2));
        constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            framework::grid::GridCompositor::st_Primary(GroupId_t::Candidates, table.Presentation({ .isEnabled = false })),
            framework::grid::GridCompositor::st_Below(GroupId_t::Form, row),
            framework::grid::GridCompositor::st_Right(GroupId_t::FormEventPlace, table)
        );
        constexpr std::array groups{ GroupId_t::Candidates, GroupId_t::Form, GroupId_t::FormEventPlace };
        auto layout = layout::GroupLayout::st_Create(composition, groups);
        const layout::RegionKey tableKey{ { GroupId_t::Candidates }, RegionId_t::CandidatesTable };
        const layout::RegionKey fieldKey{ { GroupId_t::Form }, RegionId_t::FieldName };
        auto& editor = layout.GetContent<content::FieldContent>(fieldKey);
        editor.Bind(std::make_shared<peb::data::EventDraft>());
        editor.SetValue(L"Saved");
        auto& content = layout.GetContent<content::TableContent>(tableKey);
        assert(content.GetData()->RowCount() == 0);
        const auto original = layout.GetLayoutData();
        const auto& fieldRegion = original.Find(fieldKey)->content;
        assert(!fieldRegion.Measure());
        assert(&fieldRegion.Get<content::FieldContent>() == &editor);
        assert(original.Find(tableKey)->content.Measure() == content.Bounds());
        assert(!original.Find(tableKey)->presentation.isEnabled);
        assert(!table.GetPresentation().showBackgroundGridLines);
        for (std::size_t count : { 3, 1, 0 }) {
            content.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows(
                { L"Code" },
                std::vector<Table_t::Row_t>(count, { L"001" })
            )));
            layout.Arrange();
            const auto& data = layout.GetLayoutData();
            assert(data.entries.size() == 3);
            assert((data.Find(tableKey)->bounds.HorizontalRange() == framework::grid::geometry::GridRange{ 3, 7 }));
            assert(data.Find(fieldKey)->bounds.y == 5 + 6 * count);
            assert(data.Find({ { GroupId_t::FormEventPlace }, RegionId_t::CandidatesTable })->bounds.height == 5);
            assert(&layout.GetContent<content::FieldContent>(fieldKey) == &editor && editor.GetValue() == L"Saved");
            assert(original.Find(tableKey)->content.Get<content::TableContent>().GetData()->RowCount() == 0);
        }
        try {
            content.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows({ L"A", L"B" }, {})));
            assert(false);
        } catch (const std::invalid_argument&) {
            assert(content.GetData()->ColumnCount() == 1);
        }
    }

    void CheckPresentation() {
        static constexpr Grid_t::Item_t name = form::FormFieldLayoutDesc{ .regionId = RegionId_t::FieldName };
        static constexpr Grid_t::Item_t rank = form::FormFieldLayoutDesc{ .regionId = RegionId_t::FieldRank };
        static constexpr Element column{ 1 }, row{ 2 };
        static_assert(column.GetPresentation().showBackgroundGridLines);
        static_assert(!rank.GetPresentation().showBackgroundGridLines);
        static_assert(rank.Bind().element == &rank);
        static_assert(!rank.Bind().presentation.showBackgroundGridLines);
        static constexpr auto disabled = name.Size(3, 2).Presentation({
            .showBackgroundGridLines = true,
            .isEnabled = false,
        });
        static_assert(!disabled.presentation.isEnabled);

        // Индивидуальные параметры сохраняются во вложенной композиции.
        static constexpr auto primary = Grid_t::st_HorizontalStack(rank.Size(3, 2), Grid_t::st_VerticalStack(disabled));
        static constexpr auto groups = Grid_t::st_Compose(Grid_t::st_Primary(GroupId_t::Form, primary));
        static constexpr auto aligned = name.AlignHorizontallyTo(groups.GetHorizontalRange(rank));
        static_assert(aligned.element == &name && aligned.horizontal->element == &rank);
        static_assert(!aligned.presentation.showBackgroundGridLines);
        constexpr std::array ids{ GroupId_t::Form };
        auto formLayout = layout::GroupLayout::st_Create(groups, ids);
        const layout::RegionKey nameKey{ { GroupId_t::Form }, RegionId_t::FieldName };
        const layout::RegionKey rankKey{ { GroupId_t::Form }, RegionId_t::FieldRank };
        const auto& snapshot = formLayout.GetLayoutData();
        assert(snapshot.Find(nameKey)->presentation.showBackgroundGridLines);
        assert(!snapshot.Find(nameKey)->presentation.isEnabled);
        assert(!snapshot.Find(rankKey)->presentation.showBackgroundGridLines);

        // Группа временно отключает все регионы, сохраняя их собственные параметры.
        formLayout.SetEnabled(nameKey.groupKey, false);
        formLayout.Arrange();
        assert(!snapshot.Find(rankKey)->presentation.isEnabled);
        assert(std::as_const(formLayout).GetPresentation(rankKey).isEnabled);
        formLayout.SetEnabled(nameKey.groupKey, true);
        formLayout.Arrange();
        assert(snapshot.Find(rankKey)->presentation.isEnabled);
        assert(!snapshot.Find(nameKey)->presentation.isEnabled);
        formLayout.GetPresentation(nameKey).isEnabled = true;
        formLayout.Arrange();
        assert(snapshot.Find(nameKey)->presentation.isEnabled);

        // Параметры ячейки не меняют размеры её строки и колонки.
        static constexpr auto matrix = Grid_t::st_Grid(
            Grid_t::st_Columns(column.Width(3)),
            Grid_t::st_Rows(row.Height(2)),
            Grid_t::st_Cell(column, row, name.Presentation({ .isEnabled = false }))
        );
        static_assert(matrix.GetArea(column, row).width == 3);
        matrix.VisitPlacements([](const auto& element, const auto& presentation) {
            assert(&element == &name && !presentation.isEnabled);
        });
    }

    void CheckNestedGrid() {
        using Area_t = framework::grid::geometry::GridArea;
        static constexpr Element a{ 1 }, b{ 2 }, c{ 3 }, d{ 4 };
        static constexpr Element left{ 5 }, right{ 6 }, top{ 7 }, bottom{ 8 };
        static constexpr auto nested = Grid_t::st_HorizontalStack(
            a.Size(3, 5),
            Grid_t::st_VerticalStack(b.Size(5, 2), c.Size(5, 3)),
            d.Size(4, 5)
        );
        static_assert(framework::grid::composition::concepts::IsGridComposition<decltype(nested)>);
        static_assert(nested.GetArea(c) == Area_t{ 3, 2, 5, 3 });
        static_assert(nested.Create().Bounds() == Area_t{ 0, 0, 12, 5 });

        // В ячейке допустимы как элемент, так и самостоятельная композиция.
        static constexpr auto matrix = Grid_t::st_Grid(
            Grid_t::st_Columns(left.Width(3), right.Width(12)),
            Grid_t::st_Rows(top.Height(2), bottom.Height(5)),
            Grid_t::st_Cell(left, top, a),
            Grid_t::st_Cell(right, bottom, nested)
        );
        static_assert(framework::grid::composition::concepts::IsGridComposition<decltype(matrix)>);
        static_assert(matrix.GetArea(right, bottom) == Area_t{ 3, 2, 12, 5 });
        const auto cells = matrix.Create();
        assert((cells.children.at(0).Bounds() == Area_t{ 0, 0, 3, 2 }));
        assert((cells.GetArea(c) == Area_t{ 6, 4, 5, 3 }));

        // Два содержимых в одном пересечении недопустимы.
        try {
            Grid_t::st_Grid(
                Grid_t::st_Columns(left.Width(3)),
                Grid_t::st_Rows(top.Height(2)),
                Grid_t::st_Cell(left, top, a),
                Grid_t::st_Cell(left, top, b)
            ).Create();
            assert(false);
        } catch (const std::invalid_argument&) {
        }

        // Высота повторяющегося блока влияет на позицию следующего элемента.
        static constexpr framework::grid::composition::items::GridItemsSource items{ 17 };
        static constexpr auto list = Grid_t::st_VerticalStack(
            Grid_t::st_Items(2, a.Size(1, 2)),
            Grid_t::st_Items(items, nested),
            matrix
        );
        assert((list.Create(items.Count(0)).Bounds() == Area_t{ 0, 0, 15, 11 }));
        const auto many = list.Create(items.Count(3));
        assert((many.children.back().GetArea(1, 1) == Area_t{ 3, 21, 12, 5 }));
        assert(many.children.size() == 6);
        try {
            list.Create();
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    void CheckTableDimensions() {
        using Data_t = peb::presentation::table::TableData;
        using Table_t = content::TableContent::Table_t;
        static constexpr Grid_t::Item_t column = peb::presentation::table::TableColumnLayoutDesc{};
        static constexpr peb::presentation::table::TableRowLayoutDesc header{}, row{};
        static constexpr auto grid = Grid_t::st_Grid(
            Grid_t::st_Columns(
                Grid_t::st_Items(Data_t::columns, column.Width(2))
                    .ForKey(L"fullName", column.Width(4))
                    .ForKey(L"position", column.Width(4))
            ),
            Grid_t::st_Rows(
                header.Height(3),
                Grid_t::st_Items(Data_t::rows, row.Height(2)).At(0, row.Height(7))
            )
        );
        static constexpr peb::presentation::table::TableLayoutDesc desc{
            RegionId_t::CandidatesTable,
            grid,
        };
        static constexpr auto field = peb::definitions::Composition::Form_t::Fields::name;
        static constexpr auto nested = Grid_t::st_VerticalStack(desc, field.Size(3, 1));
        constexpr auto composition = Grid_t::st_Compose(Grid_t::st_Primary(GroupId_t::Candidates, nested));
        constexpr std::array groups{ GroupId_t::Candidates };
        auto layout = layout::GroupLayout::st_Create(composition, groups);
        const layout::RegionKey fieldKey{ { GroupId_t::Candidates }, RegionId_t::FieldName };
        auto& editor = layout.GetContent<content::FieldContent>(fieldKey);
        editor.Bind(std::make_shared<peb::data::EventDraft>());
        editor.SetValue(L"Saved");
        assert(layout.GetLayoutData().Find(fieldKey)->bounds.y == 0);
        auto& table = layout.GetContent<content::TableContent>({ { GroupId_t::Candidates }, RegionId_t::CandidatesTable });
        assert(table.GetGeometry().columns.empty() && table.GetGeometry().rows.size() == 1);
        table.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows(
            { L"position", L"unknown", L"rank", L"fullName", L"taxId" },
            std::vector<Table_t::Row_t>(3, Table_t::Row_t(5))
        )));
        const auto& geometry = table.GetGeometry();
        assert((geometry.columns == std::vector<framework::grid::geometry::GridRange>{ { 0, 4 }, { 4, 2 }, { 6, 2 }, { 8, 4 }, { 12, 2 } }));
        assert((geometry.rows == std::vector<framework::grid::geometry::GridRange>{ { 0, 3 }, { 3, 7 }, { 10, 2 }, { 12, 2 } }));
        layout.Arrange();
        assert(layout.GetLayoutData().Find(fieldKey)->bounds.y == 14);
        assert(geometry.children.empty());
        assert(table.GetCaptions().at(3) == L"fullName");
        table.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows({ L"rank", L"position" }, { { L"A", L"B" } })));
        assert((geometry.columns == std::vector<framework::grid::geometry::GridRange>{ { 0, 2 }, { 2, 4 } }));
        assert((geometry.rows == std::vector<framework::grid::geometry::GridRange>{ { 0, 3 }, { 3, 7 } }));
        layout.Arrange();
        assert(layout.GetLayoutData().Find(fieldKey)->bounds.y == 10);
        assert(editor.GetValue() == L"Saved");
        assert((geometry.GetArea(1, 1) == framework::grid::geometry::GridArea{ 2, 3, 4, 7 }));

        // После очистки таблица освобождает место, но её экземпляр остаётся доступным.
        table.SetData(std::make_shared<const Table_t>(Table_t::st_FromRows({}, {})));
        layout.Arrange();
        assert(layout.GetLayoutData().entries.size() == 1);
        assert(layout.GetLayoutData().Find(fieldKey)->bounds.y == 0);
        assert(table.GetCaptions().empty());
        try {
            grid.Create(Data_t::columns.Count(2), Data_t::rows.Count(1));
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    content::FieldContent& GetField(const layout::GridLayout_t& layout, GroupId_t groupId, RegionId_t regionId) {
        const auto* region = layout.Find({ { groupId }, regionId });
        assert(region);
        return *region->content.FindShared<content::FieldContent>();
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
    static constexpr Grid_t::Item_t button = form::FormFieldLayoutDesc{};
    static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
        framework::grid::GridCompositor::st_Primary(0, firstElement.Size(4, 3)),
        framework::grid::GridCompositor::st_Right(1, framework::grid::GridCompositor::st_VerticalStack(firstElement.Size(4, 3), secondElement.Size(1, 3))),
        framework::grid::GridCompositor::st_Above(2, button.Size(2, 1), framework::grid::geometry::GridArea{ 1, 0, 2, 3 })
    );
    void CheckRangeReferences() {
        static constexpr Element target{ 9 };
        constexpr auto range = composition.GetHorizontalRange(secondElement);
        constexpr auto stack = framework::grid::GridCompositor::st_HorizontalStack(
            target.Height(2).Presentation({ .isEnabled = false }).AlignHorizontallyTo(range.Optional())
        );
        const auto missing = [](int, const Element&, std::size_t) -> std::optional<framework::grid::geometry::GridArea> {
            return std::nullopt;
        };
        assert(stack.Resolve(missing).Create().children.empty());

        const auto lookup = [](int key, const Element& element, std::size_t occurrence) {
            assert(key == 1);
            assert(&element == &secondElement || (&element == &firstElement && occurrence == 2));
            return std::optional{ framework::grid::geometry::GridArea{ 4, 5, 6, 7 } };
        };
        stack.Resolve(lookup).VisitPlacements([](const auto&, const auto& presentation) {
            assert(!presentation.isEnabled);
        });
        assert((stack.Resolve(lookup).GetArea(target) == framework::grid::geometry::GridArea{ 4, 0, 6, 2 }));
        assert((composition.GetVerticalRange(1, firstElement, 2).Resolve(lookup) == framework::grid::geometry::GridRange{ 5, 7 }));

        // Необязательность допускает только отсутствие экземпляра.
        const auto expectInvalid = [](const auto& action) {
            try {
                action();
                assert(false);
            } catch (const std::invalid_argument&) {
            }
        };
        expectInvalid([&] { range.Resolve(missing); });
        expectInvalid([&] { composition.GetHorizontalRange(firstElement).Optional(); });
        expectInvalid([&] { composition.GetHorizontalRange(target).Optional(); });
        expectInvalid([&] {
            stack.Resolve([](int, const Element&, std::size_t) {
                return std::optional{ framework::grid::geometry::GridArea{ 0, 0, 0, 1 } };
            });
        });
    }

    static_assert(composition.Primary().key == 0);
    static_assert(!composition.Primary().direction);
    static_assert(std::get<1>(composition.groups).composition.GetArea(secondElement).y == 3);
    static_assert(std::get<2>(composition.groups).anchor->x == 1);
    static_assert(std::get<2>(composition.groups).direction == framework::grid::enums::GridDirection::Above);
}

namespace tests {
    void CheckCandidateSearch() {
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        peb::EventBuilder builder;
        builder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
        peb::udk::operations::OperationManager manager{ [] {} };
        auto& workspace = builder.GetWorkspace();
        const auto& form = workspace.GetLayoutData().formLayout;
        const auto field = [&](RegionId_t regionId) -> content::FieldContent& {
            return tests::GetField(form, GroupId_t::Form, regionId);
        };
        assert(peb::EventBuilder::st_SupportsSearch(field(RegionId_t::FieldName).GetDesc().regionId));
        assert(peb::EventBuilder::st_SupportsSearch(field(RegionId_t::FieldTaxId).GetDesc().regionId));
        assert(peb::EventBuilder::st_SupportsSearch(field(RegionId_t::FieldReportName).GetDesc().regionId));
        assert(!peb::EventBuilder::st_SupportsSearch(field(RegionId_t::FieldRank).GetDesc().regionId));

        // Один фрагмент встречается в разных колонках двух строк.
        const auto source = std::make_shared<const Table_t>(Table_t::st_FromRows(
            { L"position", L"fullName", L"taxId", L"rank", L"positionCode" },
            {
                { L"Officer", L"Кандидат", L"00123", L"Major", L"102" },
                { L"Commander", L"Автор 012", L"456", L"Captain", L"101" }
            }
        ));
        builder.BeginSourceLoad(manager).apply({ .personnel = source });
        const auto search = [&](RegionId_t regionId) {
            auto operation = builder.BeginSearch(manager, regionId, L" 012 ");
            auto results = operation.execute(operation.operationScope.StopToken());
            assert(results && results->RowCount() == 1);
            operation.apply(std::move(results));
        };
        auto staleOperation = builder.BeginSearch(manager, RegionId_t::FieldTaxId, L"012");
        auto staleTable = staleOperation.execute(staleOperation.operationScope.StopToken());
        search(RegionId_t::FieldReportName);
        staleOperation.apply(std::move(staleTable));
        workspace.ApplyCandidate(0);
        assert(field(RegionId_t::FieldReportName).GetValue() == L"Автор 012");

        // Поиск по части ИПН показывает и заполняет только поля военнослужащего.
        search(RegionId_t::FieldTaxId);
        const auto& layout = workspace.GetLayoutData().candidatesTableLayout;
        const auto data = layout.entries.front().region.content.Get<content::TableContent>().GetData();
        const auto row = data->RowAt(0);
        assert(row[3] == L"Кандидат" && row[4] == L"00123" && row[8].empty());
        workspace.ApplyCandidate(0);
        assert(field(RegionId_t::FieldName).GetValue() == L"Кандидат");
        assert(field(RegionId_t::FieldTaxId).GetValue() == L"00123");
        assert(field(RegionId_t::FieldPositionCode).GetValue() == L"102");
        assert(field(RegionId_t::FieldReportName).GetValue() == L"Автор 012");
        // A failed conversion must preserve the last usable table and its selection.
        const auto invalidTable = std::make_shared<const Table_t>(Table_t::st_FromRows(
            { L"fullName" },
            { { L"Missing fields" } }
        ));
        try {
            workspace.UpdateCandidates(invalidTable, RegionId_t::FieldReportName);
            assert(false);
        } catch (const std::out_of_range&) {
        }
        workspace.ApplyCandidate(0);
        assert(field(RegionId_t::FieldReportName).GetValue() == L"Автор 012");

        // An empty result retires the previous selection.
        auto clearOperation = builder.BeginSearch(manager, RegionId_t::FieldName, L"");
        clearOperation.apply(clearOperation.execute(clearOperation.operationScope.StopToken()));
        try {
            workspace.ApplyCandidate(0);
            assert(false);
        } catch (const std::out_of_range&) {
        }

        auto oldModeOperation = builder.BeginSearch(manager, RegionId_t::FieldName, L"Автор");
        builder.SelectMode(builder.SelectedMode().id);
        oldModeOperation.apply(source);
        try {
            builder.GetWorkspace().ApplyCandidate(0);
            assert(false);
        } catch (const std::out_of_range&) {
        }
        try {
            builder.BeginSearch(manager, RegionId_t::FieldRank, L"Major");
            assert(false);
        } catch (const std::invalid_argument&) {
        }
    }

    void CheckValueIdentity() {
        using Builder_t = peb::events::FromTreatmentBuilder;
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        peb::EventBuilder builder;
        builder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
        auto& workspace = builder.GetWorkspace();
        int changes = 0;
        auto subscription = builder.SubscribePreviewChanged([&] {
            ++changes;
        });

        // Разные регионы могут читать и редактировать одно значение.
        const auto store = std::make_shared<peb::data::EventDraft>();
        constexpr auto name = peb::definitions::Composition::Form_t::Fields::name;
        constexpr form::FormFieldLayoutDesc duplicate{
            .value = name.value,
            .regionId = RegionId_t::FieldReportName,
        };
        content::FieldContent left{ name, {} };
        content::FieldContent right{ duplicate, {} };
        left.Bind(store);
        right.Bind(store);
        int updates = 0;
        auto token = right.SubscribeValueChanged([&] {
            ++updates;
        });
        left.SetValue(L"Shared");
        assert(right.GetValue() == L"Shared" && updates == 1);
        assert(store->GetData().person.fullName.nominative == L"Shared");
        store->Edit([](peb::data::EventData& eventData) {
            eventData.person.taxId = L"00123";
        });
        assert(updates == 1);
        assert(left.SetValue(L"Updated"));
        assert(right.GetValue() == L"Updated" && updates == 2);

        // Одинаковые ФИО различаются по ИПН, даже если все видимые поля совпадают.
        const auto source = std::make_shared<const Table_t>(Table_t::st_FromRows(
            { L"position", L"fullName", L"taxId", L"rank", L"positionCode" },
            {
                { L"Officer", L"Іван Петренко", L"00123", L"Major", L"102" },
                { L"Officer", L"Іван Петренко", L"00456", L"Major", L"102" },
            }
        ));
        workspace.UpdateCandidates(source, RegionId_t::FieldReportName);
        assert(changes == 0);
        workspace.ApplyCandidate(0);
        const auto first = workspace.GetFormValues();
        assert(first.report.author.taxId == L"00123");
        workspace.ApplyCandidate(0);
        assert(changes == 1);
        workspace.ApplyCandidate(1);
        assert(changes == 2);
        const auto event = Builder_t::Read(workspace.GetFormValues(), nullptr);
        assert(event.report.author.taxId == L"00456");
        assert(event.report.author.positionTitle.nominative == L"Officer");
        assert(event.person.taxId.empty());

        // Изменение звания сохраняет выбор, ручная правка ФИО разрывает связь.
        const auto& layout = workspace.GetLayoutData().formLayout;
        tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldReportRank).SetValue(L"майор");
        assert(workspace.GetFormValues().report.author.taxId == L"00456");
        tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldReportName).SetValue(L"Автор");
        assert(changes == 4);
        assert(Builder_t::Read(workspace.GetFormValues(), nullptr).report.author.taxId.empty());
        assert(Builder_t::Read(first, nullptr).report.author.taxId == L"00123");
        workspace.AddDocument();
        assert(changes == 5);
        builder.SelectMode(peb::Modes::Departure::st_ToTreatment);
        assert(changes == 6);
    }

    void CheckTreatmentData() {
        using Builder_t = peb::events::FromTreatmentBuilder;
        peb::EventBuilder eventBuilder;
        eventBuilder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
        auto& workspace = eventBuilder.GetWorkspace();
        assert(Builder_t::Read(workspace.GetFormValues(), nullptr).documents.empty());

        // Одинаковые идентификаторы полей принадлежат разным экземплярам группы.
        workspace.AddDocument();
        workspace.AddDocument();
        const auto& layout = workspace.GetLayoutData().formLayout;
        const auto number = RegionId_t::FieldDocumentNumber;
        tests::GetField(layout, GroupId_t::Form, number).SetValue(L"primary");
        auto& first = tests::GetField(layout, GroupId_t::FormExDocument, number);
        first.SetValue(L"first");
        const auto* second = layout.Find({ { GroupId_t::FormExDocument, 1 }, number });
        assert(second);
        second->content.FindShared<content::FieldContent>()->SetValue(L"second");
        tests::GetField(layout, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).SetValue(L"11.05.2025");
        tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldReportRank).SetValue(L"майор");
        tests::GetField(layout, GroupId_t::Form, RegionId_t::FieldPositionTitle).SetValue(L"лікар");

        // Модель события и контекст не зависят от последующих изменений формы.
        const auto snapshot = workspace.GetFormValues();
        first.SetValue(L"changed");
        const auto event = Builder_t::Read(snapshot, nullptr);
        assert(event.primaryDocument.number == L"primary");
        assert(event.documents.size() == 2);
        assert(event.documents[0].number == L"first");
        assert(event.documents[1].number == L"second");
        const auto context = Builder_t::CreateRenderContext(event);
        assert(context.eventDate == L"11.05.2025");
        assert(context.report.author.rank.nominative == L"майор");
        assert(context.person.positionTitle.nominative == L"лікар");
        assert(context.documents.at(1).number == L"second");
        assert(Builder_t::Read(workspace.GetFormValues(), nullptr).documents.at(0).number == L"changed");

        // Рост коллекции не должен нарушать привязку ранее созданного поля.
        workspace.AddDocument();
        assert(first.GetValue() == L"changed");
        first.SetValue(L"after growth");
        assert(workspace.GetFormValues().documents.at(0).number == L"after growth");
    }

    void CheckTreatmentPreview() {
        peb::EventBuilder eventBuilder{ tests::LookupResource };
        peb::udk::operations::OperationManager operationManager{ [] {
        } };
        eventBuilder.SelectMode(peb::Modes::Arrival::st_FromTreatment);
        auto& workspace = eventBuilder.GetWorkspace();
        workspace.AddDocument();
        const auto& formLayout = workspace.GetLayoutData().formLayout;
        const auto set = [&](GroupId_t groupId, RegionId_t regionId, std::wstring_view value) {
            tests::GetField(formLayout, groupId, regionId).SetValue(value);
        };

        // Заполняем обе роли, реквизиты и два документа.
        set(GroupId_t::Form, RegionId_t::FieldName, L"Петренко Іван");
        set(GroupId_t::Form, RegionId_t::FieldRank, L"Майор");
        set(GroupId_t::Form, RegionId_t::FieldTaxId, L"00123");
        set(GroupId_t::Form, RegionId_t::FieldReportName, L"Коваль Петро");
        set(GroupId_t::Form, RegionId_t::FieldIncomingNumber, L"IN-45");
        set(GroupId_t::FormHospital, RegionId_t::FieldHospital, L"Лікарня №7");
        set(GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate, L"15.03.2025");
        set(GroupId_t::Form, RegionId_t::FieldDocumentType, L"Довідка");
        set(GroupId_t::Form, RegionId_t::FieldDocumentNumber, L"FIRST-1");
        set(GroupId_t::FormExDocument, RegionId_t::FieldDocumentType, L"Витяг");
        set(GroupId_t::FormExDocument, RegionId_t::FieldDocumentNumber, L"NEXT-2");

        // Изменение формы после начала операции не влияет на её снимок.
        std::wstring text;
        const auto begin = [&](bool reload) {
            return eventBuilder.BeginPreview(
                operationManager,
                L"Sources/Windows/PersonalEventsBuilder/Templates",
                reload,
                [&](std::wstring result) {
                    text = std::move(result);
                }
            );
        };
        {
            auto preview = begin(false);
            set(GroupId_t::Form, RegionId_t::FieldName, L"Бондар Олег");
            preview.apply(preview.execute(preview.operationScope.StopToken()));
            for (const auto* fragment : { L"2025", L"лікарня №7", L"майор", L"Петренко Іван", L"00123", L"Коваль", L"IN-45", L"NEXT-2", }) {
                assert(text.find(fragment) != text.npos);
            }
            assert(text.find(L"FIRST-1") < text.find(L"NEXT-2"));
        }

        // Проверяем кешированный шаблон, перечитывание и переход в другой режим.
        for (bool reload : { false, true, }) {
            auto preview = begin(reload);
            preview.apply(preview.execute(preview.operationScope.StopToken()));
            assert(text.find(L"Бондар Олег") != text.npos);
        }
        eventBuilder.SelectMode(peb::Modes::StatusChange::st_TreatmentToMedicalLeave);
        assert(eventBuilder.SelectedMode().previewTemplateId.empty());
    }
} // namespace tests

int main(int argc, char** argv) try {
    tests::CheckCandidateSearch();
    tests::CheckValueIdentity();
    tests::CheckTreatmentData();
    tests::CheckTreatmentPreview();
    if (argc == 2 && std::string_view{ argv[1] } == "--personnel") {
        peb::EventBuilder builder;
        peb::udk::operations::OperationManager manager{ [] {} };
        {
            auto load = builder.BeginSourceLoad(manager);
            auto sources = load.execute(load.operationScope.StopToken());
            assert(sources.personnel && sources.personnel->RowCount() > 0 && sources.personnel->ColumnCount() == 5);
            bool hasName = false;
            bool hasRank = false;
            bool hasPosition = false;
            using Columns_t = peb::definitions::Composition::Personnel_t::Source::Columns;
            for (std::size_t index = 0; index < sources.personnel->RowCount(); ++index) {
                const auto row = sources.personnel->RowAt(index);
                peb::data::Personal personal{
                    .taxId = row[Columns_t::taxId],
                    .positionCode = row[Columns_t::positionCode],
                    .rank = { .nominative = row[Columns_t::rank] },
                    .fullName = { .nominative = row[Columns_t::fullName] },
                    .positionTitle = { .nominative = row[Columns_t::position] },
                };
                sources.declensions->Apply(personal);
                if (!personal.fullName.accusative.empty()) {
                    peb::data::Personal withoutId{ .fullName = { .nominative = personal.fullName.nominative } };
                    sources.declensions->Apply(withoutId);
                    assert(withoutId.fullName.accusative.empty());
                    hasName = true;
                }
                hasRank |= !personal.rank.genitive.empty();
                hasPosition |= !personal.positionTitle.genitive.empty();
                if (hasName && hasRank && hasPosition) {
                    break;
                }
            }
            assert(hasName);
            assert(hasRank);
            assert(hasPosition);

            // Сравниваем склонение больницы с исходной записью справочника.
            const auto configuration = peb::configuration::Configuration::LoadDefault();
            using Hospitals_t = peb::definitions::Hospitals;
            const auto source = Hospitals_t::source.Resolve(configuration);
            const auto hospitals = unitoffice::excel::core::Workbook::st_Query(source.path, source.sql);
            bool hasHospital = false;
            for (std::size_t index = 0; index < hospitals.RowCount(); ++index) {
                const auto row = hospitals.RowAt(index);
                peb::data::Hospital hospital{ .name = { .nominative = row[Hospitals_t::Columns::name] } };
                sources.declensions->Apply(hospital);
                const auto& genitive = row[Hospitals_t::Columns::genitive];
                if (!genitive.empty() && hospital.name.genitive == genitive) {
                    hasHospital = true;
                    break;
                }
            }
            assert(hasHospital);
            load.apply(std::move(sources));
        }
        {
            auto search = builder.BeginSearch(manager, RegionId_t::FieldName, L"  бОнД ");
            auto results = search.execute(search.operationScope.StopToken());
            assert(results && results->RowCount() > 0 && results->RowCount() <= 50);
            const auto count = results->RowCount();
            search.apply(std::move(results));
            const auto& layout = builder.GetWorkspace().GetLayoutData().candidatesTableLayout;
            assert(layout.entries.front().region.content.Get<content::TableContent>().GetData()->RowCount() == count);
        }
        {
            auto clear = builder.BeginSearch(manager, RegionId_t::FieldName, L"Б");
            assert(clear.execute(clear.operationScope.StopToken())->RowCount() == 0);
            manager.CancelOperation(clear.operationScope.Id());
            assert(clear.operationScope.StopToken().stop_requested());
        }
        assert(manager.GetActiveOperations().empty());
        return 0;
    }

    tests::CheckRangeReferences();
    tests::CheckComposition();
    tests::CheckGeometry();
    tests::CheckRectangles();
    tests::CheckPlacement();
    tests::CheckFormLayout();
    tests::CheckDeclaredColumns();
    tests::CheckMixedLayout();
    tests::CheckPresentation();
    tests::CheckNestedGrid();
    tests::CheckTableDimensions();

    // Повторная запись не меняет поле, а запись нового значения запрещена в режиме чтения.
    constexpr form::FormFieldLayoutDesc fieldDesc{
        .isReadOnly = true,
        .caption = L"Tr_Field_person_fullName",
        .regionId = RegionId_t::FieldName,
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

    constexpr int expectedHeight = 5;
    peb::EventBuilder eventBuilder;
    assert(eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout.entries.front().region.bounds.height == expectedHeight);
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

        // В каждом режиме колонкам результата соответствуют поля основной строки.
        const auto& candidates = eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout;
        const auto& candidateRegion = candidates.entries.at(0).region;
        const auto& candidateTable = candidateRegion.content.Get<content::TableContent>();
        assert(candidateTable.GetData()->RowCount() == 0);
        auto formRow = rankRegion->bounds;
        std::size_t fieldCount = 0;
        for (const auto& entry : layout.entries) {
            if (entry.region.bounds.y != rankRegion->bounds.y) {
                continue;
            }
            const auto range = entry.region.bounds.HorizontalRange();
            formRow = framework::grid::GridCompositor::st_Union(formRow, entry.region.bounds);
            assert(std::ranges::count(candidateTable.GetGeometry().columns, range) == 1);
            ++fieldCount;
        }
        assert(candidateTable.GetData()->ColumnCount() == fieldCount);
        assert(candidateTable.GetGeometry().columns.size() == fieldCount);
        assert(candidateRegion.bounds.HorizontalRange() == formRow.HorizontalRange());

        // Кнопка добавления документа должна стоять над полем типа документа.
        const auto* document = layout.Find({ { GroupId_t::Form }, RegionId_t::FieldDocumentType });
        const auto* button = layout.Find({ { GroupId_t::FormBtnDocument }, RegionId_t::FieldBtnAddDocument });
        assert(document && button);
        assert(!button->content.Measure());
        assert(button->content.Get<content::ButtonContent>().id == RegionId_t::FieldBtnAddDocument);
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
    const auto& initialCandidates = workspace.GetLayoutData().candidatesTableLayout;
    assert(initialCandidates.entries.front().region.bounds.height == expectedHeight);
    std::vector<Table_t::Row_t> rows(5, Table_t::Row_t(5));
    rows.front() = { L"Commander", L"Кандидат 1", L"123", L"Captain", L"101" };
    rows[1] = { L"Officer", L"Кандидат 2", L"456", L"Major", L"102" };
    const auto source = std::make_shared<const Table_t>(Table_t::st_FromRows(
        { L"position", L"fullName", L"taxId", L"rank", L"positionCode" },
        std::move(rows)
    ));
    // У рапортующего берём только звание, ФИО и код должности.
    workspace.UpdateCandidates(source, RegionId_t::FieldReportName);
    const auto getValue = [&](RegionId_t regionId) {
        return tests::GetField(firstForm, GroupId_t::Form, regionId).GetValue();
    };
    workspace.ApplyCandidate(1);
    assert(getValue(RegionId_t::FieldReportName) == L"Кандидат 2");
    assert(getValue(RegionId_t::FieldReportRank) == L"Major");
    assert(getValue(RegionId_t::FieldReportPositionCode) == L"102");
    assert(getValue(RegionId_t::FieldName).empty());
    const auto& report = workspace.GetLayoutData().candidatesTableLayout.entries.front().region.content.Get<content::TableContent>();
    const auto reportData = report.GetData();
    const auto reportRow = reportData->RowAt(0);
    for (std::size_t i = 0; i < reportData->ColumnCount(); ++i) {
        if (i < 7 || i > 9) {
            assert(reportRow[i].empty());
        }
    }
    assert(reportRow[7] == L"Captain" && reportRow[8] == L"Кандидат 1" && reportRow[9] == L"101");
    assert(reportData->ColumnAt(8).Metadata() == L"reportName");

    // Повторный поиск по основному полю очищает колонки рапортующего.
    workspace.UpdateCandidates(source, RegionId_t::FieldName);
    {
        int notifications = 0;
        auto& nameField = tests::GetField(firstForm, GroupId_t::Form, RegionId_t::FieldName);
        auto subscription = nameField.SubscribeValueChanged([&] {
            ++notifications;
            assert(getValue(RegionId_t::FieldRank) == L"Captain");
            assert(getValue(RegionId_t::FieldTaxId) == L"123");
            assert(getValue(RegionId_t::FieldPositionTitle) == L"Commander");
            assert(getValue(RegionId_t::FieldPositionCode) == L"101");
        });
        workspace.ApplyCandidate(0);
        workspace.ApplyCandidate(0);
        assert(notifications == 1);
        subscription.reset();
        nameField.SetValue(L"Проверка отписки");
        nameField.SetValue(L"Кандидат 1");
        assert(notifications == 1);
        assert(getValue(RegionId_t::FieldName) == L"Кандидат 1");
        assert(getValue(RegionId_t::FieldReportName) == L"Кандидат 2");
        try {
            workspace.ApplyCandidate(source->RowCount());
            assert(false);
        } catch (const std::out_of_range&) {
            assert(getValue(RegionId_t::FieldName) == L"Кандидат 1");
        }
    }
    const auto& firstCandidates = workspace.GetLayoutData().candidatesTableLayout;
    assert(firstCandidates.entries.size() == 1);
    const auto& region = firstCandidates.entries.front().region;
    const auto& table = region.content.Get<content::TableContent>();
    assert(table.GetData()->ColumnCount() == 16 && table.GetData()->RowCount() == 5);
    assert(table.GetData()->RowAt(0)[3] == L"Кандидат 1");
    const auto& columns = table.GetGeometry().columns;
    const auto fieldRange = [&](RegionId_t regionId) {
        return firstForm.Find({ { GroupId_t::Form }, regionId })->bounds.HorizontalRange();
    };
    assert(columns.size() == 16);
    assert(columns[2] == fieldRange(RegionId_t::FieldRank));
    assert(columns[3] == fieldRange(RegionId_t::FieldName));
    assert(columns[4] == fieldRange(RegionId_t::FieldTaxId));
    assert(columns[5] == fieldRange(RegionId_t::FieldPositionCode));
    assert(columns[6] == fieldRange(RegionId_t::FieldPositionTitle));
    assert(table.GetCaptions().at(6) == L"Tr_Field_position_title");
    assert(table.GetData()->ColumnAt(6).Metadata() == L"position");
    assert(table.GetData()->RowAt(0)[2] == L"Captain");
    assert(table.GetData()->RowAt(0)[5] == L"101");
    assert(table.GetData()->RowAt(0)[6] == L"Commander");
    assert(table.GetData()->RowAt(0)[7].empty() && table.GetData()->RowAt(0)[8].empty() && table.GetData()->RowAt(0)[9].empty());
    assert(reportRow[8] == L"Кандидат 1");
    assert((table.GetGeometry().rows == std::vector<framework::grid::geometry::GridRange>{ { 0, 5 }, { 5, 6 }, { 11, 6 }, { 17, 6 }, { 23, 6 }, { 29, 6 } }));
    assert(region.bounds.x == -2 && region.bounds.width == 16);
    assert(region.bounds.height == 35);

    // Проверяем геометрию со смещением через обычное создание содержимого.
    content::TableContent shifted{ [&](auto& data, auto& captions) {
        const bool updating = data != nullptr;
        data = table.GetData();
        captions = table.GetCaptions();
        auto geometry = table.GetGeometry();
        geometry.columns[0].offset = -3;
        geometry.rows.back().offset += 2;
        if (updating) {
            geometry.rows.pop_back();
        }
        return geometry;
    } };
    assert((shifted.Bounds() == framework::grid::geometry::GridArea{ -3, 0, 17, 37 }));
    auto overlapping = shifted.GetGeometry();
    overlapping.columns[1].offset = -3;
    try {
        overlapping.Bounds();
        assert(false);
    } catch (const std::invalid_argument&) {
    }

    // Ошибка обновления должна оставить прежний снимок доступным.
    try {
        shifted.SetData(source);
        assert(false);
    } catch (const std::invalid_argument&) {
        assert(shifted.GetData() == table.GetData());
        assert(shifted.GetGeometry().rows.size() == 6);
        assert(shifted.GetCaptions() == table.GetCaptions());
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
        assert(next->bounds.HorizontalRange() == previous->bounds.HorizontalRange());
        assert(next->bounds.y == previous->bounds.VerticalRange().End());
        assert(next->content.FindShared<content::FieldContent>()->GetValue().empty());
    }

    // В основной строке и расширении совпадают идентификаторы полей документа.
    tests::GetField(expanded, GroupId_t::Form, RegionId_t::FieldDocumentNumber).SetValue(L"001");
    tests::GetField(expanded, GroupId_t::FormArrivalDate, RegionId_t::FieldArrivalDate).SetValue(L"10.05");
    eventBuilder.SelectMode(peb::Modes::Departure::st_ToAnnualLeave);
    const auto& departure = eventBuilder.GetWorkspace().GetLayoutData().formLayout;
    assert(eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout.entries.front().region.bounds.height == expectedHeight);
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
    assert(eventBuilder.GetWorkspace().GetLayoutData().candidatesTableLayout.entries.front().region.bounds.height == expectedHeight);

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
} catch (const std::exception& exception) {
    std::fprintf(stderr, "%s\n", exception.what());
    return 1;
}