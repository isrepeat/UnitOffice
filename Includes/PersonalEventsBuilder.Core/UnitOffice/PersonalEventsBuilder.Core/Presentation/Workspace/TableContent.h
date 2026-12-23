#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Grid/GridArea.h"

#include "TableGeometry.h"

#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct TableContent {
        std::shared_ptr<const excel::core::Table<std::wstring>> data;
        TableGeometry geometry;

        grid::GridArea Bounds() const;
    };
}