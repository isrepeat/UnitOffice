#include "UnitOffice/PersonalEventsBuilder.Core/Modes/EventModeCatalog.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Definitions/EventModes.h"

#include <algorithm>
#include <stdexcept>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        std::vector<EventModeDefinition> CreateDefaultModes() {
            return {
                {
                    .id = Modes::Arrival::st_FromTreatment,
                    .previewTemplateId = L"FromTreatment",
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::GroupId::FormHospital,
                        enums::GroupId::FormArrivalDate,
                    },
                },
                {
                    .id = Modes::Arrival::st_FromAnnualLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormArrivalDate,
                    },
                },
                {
                    .id = Modes::Arrival::st_FromFamilyLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormArrivalDate,
                    },
                },
                {
                    .id = Modes::Arrival::st_FromMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Arrival,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormArrivalDate,
                    },
                },
                {
                    .id = Modes::Departure::st_ToTreatment,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::GroupId::FormDepartureDate,
                    },
                },
                {
                    .id = Modes::Departure::st_ToAnnualLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormDepartureDate,
                        enums::GroupId::FormDepartureTerm,
                    },
                },
                {
                    .id = Modes::Departure::st_ToFamilyLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormDepartureDate,
                        enums::GroupId::FormDepartureTerm,
                    },
                },
                {
                    .id = Modes::Departure::st_ToMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::Departure,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormDepartureDate,
                        enums::GroupId::FormDepartureTerm,
                        enums::GroupId::FormExDocument,
                    },
                },
                {
                    .id = Modes::StatusChange::st_AwolToBusinessTrip,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormStatusChangeDate,
                        enums::GroupId::FormDepartureTerm,
                    },
                },
                {
                    .id = Modes::StatusChange::st_MedicalLeaveToHospital,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::GroupId::FormStatusChangeDate,
                    },
                },
                {
                    .id = Modes::StatusChange::st_TreatmentToMedicalLeave,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormStatusChangeDate,
                        enums::GroupId::FormDepartureTerm,
                        enums::GroupId::FormExDocument,
                        enums::GroupId::FormExDocument,
                    },
                },
                {
                    .id = Modes::StatusChange::st_MedicalLeaveToTreatment,
                    .set = enums::EventModeSet::Base,
                    .group = enums::EventModeGroup::StatusChange,
                    .formGroups = {
                        enums::GroupId::FormEventPlace,
                        enums::GroupId::FormStatusChangeDate,
                        enums::GroupId::FormDepartureTerm,
                        enums::GroupId::FormExDocument,
                    },
                },
            };
        }
    } // namespace details

    EventModeCatalog::EventModeCatalog()
        : modes{ details::CreateDefaultModes() } {
        static constexpr std::array commonGroups{
            enums::GroupId::Form,
            enums::GroupId::FormBtnDocument,
        };
        for (auto& mode : this->modes) {
            mode.formGroups.insert(mode.formGroups.begin(), commonGroups.begin(), commonGroups.end());
        }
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