#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    class FormBuilder {
    public:
        //
        // Api
        //
        static workspace::GridLayout_t st_CreateLayout(std::span<const enums::GroupId> groups);
        static void st_AppendDocument(workspace::GridLayout_t& layout);
    };
}