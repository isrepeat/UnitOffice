#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/GroupLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/EventModeDefinition.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct WorkspaceBuilder {
        static GroupLayout st_CreateFormLayout(const EventModeDefinition& eventModeDefinition);
        static GroupLayout st_CreateCandidatesTableLayout(const EventModeDefinition& eventModeDefinition);
    };
}