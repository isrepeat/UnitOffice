#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridArea.h"

#include "../../Grid/Geometry/StyleSheetBuilder.p.h"

#include "FormSelector.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form::geometry {
    // Размеры заданы в делениях сетки формы.
    inline constexpr auto styleSheet = grid::geometry::StyleSheetBuilder::st_Create(
        grid::geometry::StyleSheetBuilder::st_Rule(
            FormSelector::st_Type<enums::Element::Field>(),
            { .width = 1, .height = 3 }
        ),
        grid::geometry::StyleSheetBuilder::st_Rule(
            FormSelector::st_Type<enums::Element::Button>(),
            { .width = 1, .height = 1 }
        )
    );

    // Минимальная область формы общая для всех режимов.
    inline constexpr grid::GridArea formBounds{ -3, 0, 18, styleSheet.Resolve(Context{ enums::Element::Field }).height.value() };
}