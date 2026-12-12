#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridArea.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include "../Grid/Geometry/StyleSheet.p.h"

#include "Enums/Element.p.h"

#include <optional>
#include <limits>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::geometry {
    struct Context {
        enums::Element element;
        std::optional<enums::GroupId> groupId;
        std::optional<enums::RegionId> regionId;
    };

    template<enums::Element Value>
    consteval auto type() {
        return grid::geometry::Selector{ [](const Context& context) {
            return context.element == Value;
        } };
    }

    template<enums::GroupId Value>
    consteval auto group() {
        return grid::geometry::Selector{ [](const Context& context) {
            return context.groupId == Value;
        } };
    }

    template<enums::RegionId Value>
    consteval auto region() {
        return grid::geometry::Selector{ [](const Context& context) {
            return context.regionId == Value;
        } };
    }

    // Размеры заданы в делениях соответствующей сетки формы или кандидатов.
    inline constexpr auto workspace = grid::geometry::stylesheet(
        grid::geometry::rule(type<enums::Element::Field>(), { .width = 1, .height = 3 }),
        grid::geometry::rule(type<enums::Element::Button>(), { .width = 1, .height = 1 }),
        grid::geometry::rule(type<enums::Element::TableHeader>(), { .height = 5 }),
        grid::geometry::rule(type<enums::Element::TableRow>(), { .height = 6 })
    );

    // Минимальная область формы общая для всех режимов.
    inline constexpr grid::GridArea formBounds{ -3, 0, 18, workspace.Resolve(Context{ enums::Element::Field }).height.value() };

    inline constexpr int headerHeight = workspace.Resolve(Context{ enums::Element::TableHeader }).height.value();
    inline constexpr int rowHeight = workspace.Resolve(Context{ enums::Element::TableRow }).height.value();

    // Основная часть и расширение строки занимают равные доли.
    static_assert(rowHeight <= std::numeric_limits<int>::max() / 2);
    inline constexpr int expandedRowHeight = rowHeight * 2;
}