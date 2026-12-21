#pragma once
#include "../Tables/TableContent.h"
#include "../Form/FormButtonData.h"
#include "../Form/FormField.h"
#include "../Grid/GridLayoutData.h"
#include "../Grid/RegionKey.h"

#include <variant>
#include <memory>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    using RegionContent_t = std::variant<std::shared_ptr<form::FormField>, form::FormButtonData, tables::TableContent>;
    using GridLayout_t = grid::GridLayoutData<RegionContent_t, grid::RegionKey>;

    struct WorkspaceLayout {
        GridLayout_t form;
        GridLayout_t candidates;
    };
}