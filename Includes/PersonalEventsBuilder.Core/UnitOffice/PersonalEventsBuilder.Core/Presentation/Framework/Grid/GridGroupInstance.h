#pragma once
#include "../Enums/GridDirection.h"

#include "GridArea.h"

#include <optional>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<class TGroupKey, class TEntry>
    struct GridGroupInstance {
        TGroupKey groupKey;
        std::optional<enums::GridDirection> direction;
        std::optional<GridArea> anchor;
        std::vector<TEntry> regions;
        bool isVisible = true;
        bool isEnabled = true;
    };
}