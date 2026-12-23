#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class FormBuilder {
    public:
        //
        // Api
        //
        static GridLayout_t st_CreateLayout(std::span<const enums::GroupId> groupIds);
        static void st_AppendDocument(GridLayout_t& layout);
    };
}