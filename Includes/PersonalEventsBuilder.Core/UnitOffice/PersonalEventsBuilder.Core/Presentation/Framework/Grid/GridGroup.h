#pragma once
#include "../Enums/GridDirection.h"

#include "GridArea.h"

#include <optional>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<class TKey, class TComposition>
    struct GridGroup {
        TKey key;
        TComposition gridRegionComposition;
        std::optional<enums::GridDirection> direction;
        std::optional<GridArea> anchor;
    };
}