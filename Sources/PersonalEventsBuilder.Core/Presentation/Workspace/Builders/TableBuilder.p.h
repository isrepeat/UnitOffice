#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"

#include "../Composition/LayoutSchemas.p.h"

#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct TableBuilder {
        static GridLayout_t st_CreateLayout(
            const TableLayoutSchema& schema,
            std::shared_ptr<const excel::core::Table<std::wstring>> data
        );
    };
}