#include "UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h"

#include <algorithm>
#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    EventModeCatalog::EventModeCatalog()
        : modes{
            {modes::arrival::FromTreatment, EventModeGroup::Arrival, EventModeSet::Base, L"Document"},
            {modes::arrival::FromAnnualLeave, EventModeGroup::Arrival, EventModeSet::Base, L"Treatment"},
            {modes::arrival::FromMedicalLeave, EventModeGroup::Arrival, EventModeSet::Base, L"DocumentAndTreatment"},
            {modes::arrival::FromFamilyLeave, EventModeGroup::Arrival, EventModeSet::Base, L"Primary"},
            {modes::departure::ToTreatment, EventModeGroup::Departure, EventModeSet::Base, L"Primary"},
            {modes::departure::ToAnnualLeave, EventModeGroup::Departure, EventModeSet::Base, L"Primary"},
            {modes::departure::ToMedicalLeave, EventModeGroup::Departure, EventModeSet::Base, L"Primary"},
            {modes::departure::ToFamilyLeave, EventModeGroup::Departure, EventModeSet::Base, L"Primary"},
            {modes::statuschange::MedicalLeaveToTreatment, EventModeGroup::StatusChange, EventModeSet::Base, L"Primary"},
            {modes::statuschange::TreatmentToMedicalLeave, EventModeGroup::StatusChange, EventModeSet::Base, L"Primary"},
            {modes::statuschange::MedicalLeaveToHospital, EventModeGroup::StatusChange, EventModeSet::Base, L"Primary"},
            {modes::statuschange::AwolToBusinessTrip, EventModeGroup::StatusChange, EventModeSet::Base, L"Primary"}
        } {
    }

    const std::vector<EventModeDefinition>& EventModeCatalog::Modes() const noexcept {
        return this->modes;
    }

    const EventModeDefinition& EventModeCatalog::Find(const EventModeId& eventModeId) const {
        auto found = std::ranges::find(this->modes, eventModeId, &EventModeDefinition::id);
        if (found == this->modes.end()) {
            throw std::invalid_argument("Unknown event mode");
        }
        return *found;
    }

    void EventModeCatalog::AddModes(const std::vector<EventModeDefinition>& definitions) {
        auto next = this->modes;
        for (const auto& definition : definitions) {
            if (definition.id.value.find_first_not_of(L" \r\n\t") == std::wstring::npos) {
                throw std::invalid_argument("Empty event mode ID");
            }
            if (std::ranges::find(next, definition.id, &EventModeDefinition::id) != next.end()) {
                throw std::invalid_argument("Configured event mode ID already exists in the catalog or in this batch");
            }
            next.push_back(definition);
        }
        this->modes.swap(next);
    }
}