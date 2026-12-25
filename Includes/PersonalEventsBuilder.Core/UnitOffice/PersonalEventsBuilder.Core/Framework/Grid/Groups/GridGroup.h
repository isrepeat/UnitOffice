#pragma once
#include "../Composition/GridComposition.h"
#include "../Enums/GridDirection.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::framework::grid::groups {
    template<class TKey, composition::concepts::IsGridComposition TComposition>
    struct GridGroup {
        TKey key;
        TComposition composition;
        std::optional<enums::GridDirection> direction;
        std::optional<geometry::GridArea> anchor;
    };
}