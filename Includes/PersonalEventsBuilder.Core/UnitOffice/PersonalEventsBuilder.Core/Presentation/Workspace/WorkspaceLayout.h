#pragma once
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include "ButtonContent.h"
#include "FieldContent.h"
#include "TableContent.h"

#include <variant>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    using RegionContent_t = std::variant<std::shared_ptr<FieldContent>, ButtonContent, TableContent>;
    using GridLayout_t = grid::GridLayoutData<RegionContent_t, grid::RegionKey>;

    struct WorkspaceLayout {
        GridLayout_t form;
        GridLayout_t candidates;
    };
}