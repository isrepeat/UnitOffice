#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct WorkspacePresentation {
        static WorkspaceLayout st_Create(std::span<const enums::GroupId> groups);
    };
}