#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridArea.h"

#include "../../Grid/Geometry/StyleSheetBuilder.p.h"

#include "WorkspaceSelector.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::geometry {
    // Размеры заданы в делениях сетки формы.
    inline constexpr auto workspace = grid::geometry::StyleSheetBuilder::st_Create(
        grid::geometry::StyleSheetBuilder::st_Rule(
            WorkspaceSelector::st_Type<enums::Element::Field>(),
            { .width = 1, .height = 3 }
        ),
        grid::geometry::StyleSheetBuilder::st_Rule(
            WorkspaceSelector::st_Type<enums::Element::Button>(),
            { .width = 1, .height = 1 }
        )
    );

    // Минимальная область формы общая для всех режимов.
    inline constexpr grid::GridArea formBounds{ -3, 0, 18, workspace.Resolve(Context{ enums::Element::Field }).height.value() };
}