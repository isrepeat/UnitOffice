#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Presentation/Workspace/Builders/WorkspaceBuilder.p.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() {
        this->SelectMode(modes::statuschange::st_TreatmentToMedicalLeave);
    }

    //
    // Api
    //
    const EventModeCatalog& EventBuilder::Catalog() const noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    const presentation::workspace::WorkspaceLayout& EventBuilder::GetWorkspaceLayout() const {
        return this->mapEventModeIdToWorkspaceLayout.at(this->selectedMode);
    }

    void EventBuilder::AddDocument() {
        presentation::workspace::WorkspaceBuilder::st_AppendDocument(this->mapEventModeIdToWorkspaceLayout.at(this->selectedMode));
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);

        // Создаём обе раскладки при первом выборе режима.
        if (!this->mapEventModeIdToWorkspaceLayout.contains(mode.id)) {
            this->mapEventModeIdToWorkspaceLayout.emplace(
                mode.id,
                presentation::workspace::WorkspaceBuilder::st_CreateLayout(mode.formGroups)
            );
        }
        this->selectedMode = mode.id;
    }
}