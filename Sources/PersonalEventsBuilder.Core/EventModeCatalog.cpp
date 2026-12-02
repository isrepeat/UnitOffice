#include "UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h"

#include <algorithm>
#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    EventModeCatalog::EventModeCatalog()
        : modes{
            { modes::arrival::FromTreatment, EventModeSet::Base, EventModeGroup::Arrival, model::FormFeature::Document },
            { modes::arrival::FromAnnualLeave, EventModeSet::Base, EventModeGroup::Arrival, model::FormFeature::Treatment },
            { modes::arrival::FromFamilyLeave, EventModeSet::Base, EventModeGroup::Arrival, model::FormFeature::None },
            { modes::arrival::FromMedicalLeave, EventModeSet::Base, EventModeGroup::Arrival, model::FormFeature::Document | model::FormFeature::Treatment },
            { modes::departure::ToTreatment, EventModeSet::Base, EventModeGroup::Departure, model::FormFeature::None },
            { modes::departure::ToAnnualLeave, EventModeSet::Base, EventModeGroup::Departure, model::FormFeature::None },
            { modes::departure::ToFamilyLeave, EventModeSet::Base, EventModeGroup::Departure, model::FormFeature::None },
            { modes::departure::ToMedicalLeave, EventModeSet::Base, EventModeGroup::Departure, model::FormFeature::None },
            { modes::statuschange::AwolToBusinessTrip, EventModeSet::Base, EventModeGroup::StatusChange, model::FormFeature::None },
            { modes::statuschange::MedicalLeaveToHospital, EventModeSet::Base, EventModeGroup::StatusChange, model::FormFeature::None },
            { modes::statuschange::TreatmentToMedicalLeave, EventModeSet::Base, EventModeGroup::StatusChange, model::FormFeature::None },
            { modes::statuschange::MedicalLeaveToTreatment, EventModeSet::Base, EventModeGroup::StatusChange, model::FormFeature::None },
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
}