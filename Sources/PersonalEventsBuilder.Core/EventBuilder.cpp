#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() = default;

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        this->selectedMode = this->eventModeCatalog.Find(eventModeId).id;
    }

    std::wstring_view EventBuilder::GetMessage() const noexcept {
        return L"Hello, World!";
    }
}