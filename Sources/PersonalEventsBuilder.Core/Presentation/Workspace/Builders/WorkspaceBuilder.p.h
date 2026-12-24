#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <memory>
#include <string>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct WorkspaceBuilder {
        static WorkspaceLayout st_CreateLayout(std::span<const enums::GroupId> groupIds);
        static void st_AppendDocument(WorkspaceLayout& workspaceLayout);

    private:
        static std::shared_ptr<const excel::core::Table<std::wstring>> st_CreateSampleCandidates();
    };
}