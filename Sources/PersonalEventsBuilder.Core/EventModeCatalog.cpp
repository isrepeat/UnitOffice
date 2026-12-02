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
                    .formFeatures = model::FormFeature::SourcePlace,
                },
                {
                    .id = modes::arrival::FromAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .formFeatures = model::FormFeature::EventPlace
                        | model::FormFeature::ArrivalDate,
                },
                {
                    .id = modes::arrival::FromFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::arrival::FromMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Arrival,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::departure::ToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .formFeatures = model::FormFeature::DestinationPlace
                        | model::FormFeature::DepartureTerm,
                },
                {
                    .id = modes::departure::ToAnnualLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::departure::ToFamilyLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::departure::ToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::Departure,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::statuschange::AwolToBusinessTrip,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::statuschange::MedicalLeaveToHospital,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .formFeatures = model::FormFeature::None,
                },
                {
                    .id = modes::statuschange::TreatmentToMedicalLeave,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .formFeatures = model::FormFeature::SourcePlace
                        | model::FormFeature::EventPlace
                        | model::FormFeature::StatusChangeDate
                        | model::FormFeature::DepartureTerm
                        | model::FormFeature::AdditionalDocuments,
                },
                {
                    .id = modes::statuschange::MedicalLeaveToTreatment,
                    .set = EventModeSet::Base,
                    .group = EventModeGroup::StatusChange,
                    .formFeatures = model::FormFeature::None,
                },
            };
        }
    } // namespace details

    EventModeCatalog::EventModeCatalog()
        : modes{ details::CreateDefaultModes() } {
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