#include "UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h"

#include <algorithm>
#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        static std::vector<EventModeDefinition> st_CreateDefaultModes() {
            return {
                {
                    .id = modes::arrival::st_FromTreatment,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::FormGroupId::SourcePlace,
                    },
                },
                {
                    .id = modes::arrival::st_FromAnnualLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::FormGroupId::EventPlace,
                        enums::FormGroupId::ArrivalDate,
                    },
                },
                {
                    .id = modes::arrival::st_FromFamilyLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                },
                {
                    .id = modes::arrival::st_FromMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                },
                {
                    .id = modes::departure::st_ToTreatment,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::FormGroupId::DestinationPlace,
                        enums::FormGroupId::DepartureTerm,
                    },
                },
                {
                    .id = modes::departure::st_ToAnnualLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::FormGroupId::DepartureTerm,
                    },
                },
                {
                    .id = modes::departure::st_ToFamilyLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                },
                {
                    .id = modes::departure::st_ToMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                },
                {
                    .id = modes::statuschange::st_AwolToBusinessTrip,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                },
                {
                    .id = modes::statuschange::st_MedicalLeaveToHospital,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::FormGroupId::Document,
                    },
                },
                {
                    .id = modes::statuschange::st_TreatmentToMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::FormGroupId::SourcePlace,
                        enums::FormGroupId::EventPlace,
                        enums::FormGroupId::StatusChangeDate,
                        enums::FormGroupId::DepartureTerm,
                        enums::FormGroupId::Document,
                        enums::FormGroupId::Document,
                    },
                },
                {
                    .id = modes::statuschange::st_MedicalLeaveToTreatment,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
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