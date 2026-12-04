#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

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