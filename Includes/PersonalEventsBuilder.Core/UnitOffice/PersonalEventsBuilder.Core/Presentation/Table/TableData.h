#pragma once
#include "../../Framework/Grid/Composition/Items/GridItemsSource.h"

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableData {
        static constexpr framework::grid::composition::items::GridItemsSource columns{ 0 };
        static constexpr framework::grid::composition::items::GridItemsSource rows{ 1 };
    };
}