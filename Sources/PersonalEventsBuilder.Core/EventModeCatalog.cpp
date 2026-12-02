#include "UnitOffice/PersonalEventsBuilder.Core/EventModeCatalog.h"

#include <algorithm>
#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        static std::vector<EventModeDefinition> CreateDefaultModes() {
            return {
                {
                    .id = modes::arrival::FromTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .form = {
                        .additionalGroups = {
                            model::FormGroupId::SourcePlace,
                        },
                    },
                },
                {
                    .id = modes::arrival::FromAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .form = {
                        .additionalGroups = {
                            model::FormGroupId::EventPlace,
                            model::FormGroupId::ArrivalDate,
                        },
                    },
                },
                {
                    .id = modes::arrival::FromFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .form = {},
                },
                {
                    .id = modes::arrival::FromMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .form = {},
                },
                {
                    .id = modes::departure::ToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .form = {
                        .additionalGroups = {
                            model::FormGroupId::DestinationPlace,
                            model::FormGroupId::DepartureTerm,
                        },
                    },
                },
                {
                    .id = modes::departure::ToAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .form = {},
                },
                {
                    .id = modes::departure::ToFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .form = {},
                },
                {
                    .id = modes::departure::ToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .form = {},
                },
                {
                    .id = modes::statuschange::AwolToBusinessTrip,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .form = {},
                },
                {
                    .id = modes::statuschange::MedicalLeaveToHospital,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .form = {},
                },
                {
                    .id = modes::statuschange::TreatmentToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .form = {
                        .additionalGroups = {
                            model::FormGroupId::SourcePlace,
                            model::FormGroupId::EventPlace,
                            model::FormGroupId::StatusChangeDate,
                            model::FormGroupId::DepartureTerm,
                        },
                        .additionalDocuments = AdditionalDocumentsDefinition{
                            .initialDocuments = {
                                DocumentKind::MedicalBoardCertificate,
                                DocumentKind::MedicalCard,
                            },
                        },
                    },
                },
                {
                    .id = modes::statuschange::MedicalLeaveToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .form = {},
                },
            };
        }
    } // namespace details

    EventModeCatalog::EventModeCatalog()
        : modes{ details::CreateDefaultModes() } {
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