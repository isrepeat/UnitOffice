#include "UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h"

#include <algorithm>
#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        static std::vector<EventModeDefinition> st_CreateDefaultModes() {
            return {
                {
                    .id = modes::arrival::st_FromTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                },
                {
                    .id = modes::arrival::st_FromAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                },
                {
                    .id = modes::arrival::st_FromFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                },
                {
                    .id = modes::arrival::st_FromMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                },
                {
                    .id = modes::departure::st_ToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                },
                {
                    .id = modes::departure::st_ToAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                },
                {
                    .id = modes::departure::st_ToFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                },
                {
                    .id = modes::departure::st_ToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                },
                {
                    .id = modes::statuschange::st_AwolToBusinessTrip,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                },
                {
                    .id = modes::statuschange::st_MedicalLeaveToHospital,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                },
                {
                    .id = modes::statuschange::st_TreatmentToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                },
                {
                    .id = modes::statuschange::st_MedicalLeaveToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                },
            };
        }
    } // namespace details

    EventModeCatalog::EventModeCatalog()
        : modes{ details::st_CreateDefaultModes() } {
    }

    //
    // Api
    //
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