#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class WorkspacePresentation {
    public:
        //
        // Api
        //
        static forms::FormLayout_t st_CreateFormLayout(std::span<const enums::GroupId> groups);
        static void st_AppendDocument(forms::FormLayout_t& layout);
    };
}