#pragma once
#include "../Layout/GridLayoutTypes.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct WorkspaceLayoutData {
        const layout::GridLayout_t& formLayout;
        const layout::GridLayout_t& candidatesTableLayout;
    };
}