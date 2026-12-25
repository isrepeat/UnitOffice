#pragma once
#include "../Geometry/GridArea.h"
#include "../Enums/GridDirection.h"

#include <functional>
#include <optional>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::framework::grid::groups {
    template<class TGroupKey, class TEntry>
    struct GridGroupInstance {
        TGroupKey groupKey;
        std::optional<enums::GridDirection> direction;
        std::optional<geometry::GridArea> anchor;
        std::vector<TEntry> regions;
        std::function<void(std::vector<TEntry>&)> arrange;
        bool isVisible = true;
        bool isEnabled = true;
    };
}