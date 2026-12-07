#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder()
        : formLayout{ presentation::workspace::WorkspacePresentation::st_CreateFormLayout(this->SelectedMode().formGroups) } {
    }

    //
    // Api
    //
    const presentation::forms::FormLayout& EventBuilder::GetFormLayout() const {
        return this->formLayout;
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>> EventBuilder::GetCandidateLayout() const {
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(this->formLayout);
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        auto layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
        this->selectedMode = mode.id;
        this->formLayout = std::move(layout);
    }
}