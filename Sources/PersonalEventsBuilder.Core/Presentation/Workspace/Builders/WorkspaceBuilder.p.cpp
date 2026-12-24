#include "WorkspaceBuilder.p.h"

#include "../Composition/CandidatesTableComposition.p.h"
#include "../Composition/FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    GroupLayout WorkspaceBuilder::st_CreateFormLayout(const EventModeDefinition& eventModeDefinition) {
        return GroupLayout::st_Create(FormComposition::composition, eventModeDefinition.formGroups);
    }

    GroupLayout WorkspaceBuilder::st_CreateCandidatesTableLayout(const EventModeDefinition& eventModeDefinition) {
        return GroupLayout::st_Create(CandidatesTableComposition::composition, eventModeDefinition.candidatesTableGroups);
    }
}