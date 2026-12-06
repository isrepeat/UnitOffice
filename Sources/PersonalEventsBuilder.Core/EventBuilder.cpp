#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

namespace unitoffice::personaleventsbuilder::core {
    //
    // Api
    //
    unitoffice::excel::core::Table<std::wstring> EventBuilder::GetCandidateTable() const {
        return unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            {L"Name", L"Rank"},
            {
                {L"Olena Kovalenko", L"Sergeant"},
                {L"Andrii Bondar", L"Private"},
            }
        );
    }

    presentation::forms::FormLayout EventBuilder::GetFormLayout() const {
        return presentation::workspace::WorkspacePresentation::st_CreateFormLayout(this->SelectedMode().formGroups);
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>> EventBuilder::GetCandidateLayout() const {
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(this->GetCandidateTable());
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        this->selectedMode = this->eventModeCatalog.Find(eventModeId).id;
    }
}