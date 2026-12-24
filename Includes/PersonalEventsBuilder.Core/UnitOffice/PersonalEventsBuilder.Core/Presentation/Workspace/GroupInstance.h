#pragma once
#include "../../Enums/GridDirection.h"
#include "../Grid/GridArea.h"

#include "WorkspaceLayout.h"
#include "GroupKey.h"

#include <optional>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct GroupInstance {
        GroupKey groupKey;
        std::optional<enums::GridDirection> direction;
        std::optional<grid::GridArea> anchor;
        std::vector<GridLayout_t::Entry_t> regions;
        bool isVisible = true;
        bool isEnabled = true;
    };
}