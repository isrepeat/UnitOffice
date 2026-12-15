#pragma once
#include "Enums/EventModeGroup.h"
#include "Enums/EventModeSet.h"
#include "Enums/GroupId.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct EventModeId {
        std::wstring value;
        bool operator==(const EventModeId&) const = default;
    };

    namespace modes {
        namespace arrival {
            inline const EventModeId st_FromTreatment{ L"unitoffice.arrival.from-treatment" };
            inline const EventModeId st_FromAnnualLeave{ L"unitoffice.arrival.from-annual-leave" };
            inline const EventModeId st_FromMedicalLeave{ L"unitoffice.arrival.from-medical-leave" };
            inline const EventModeId st_FromFamilyLeave{ L"unitoffice.arrival.from-family-leave" };
        } // namespace arrival

        namespace departure {
            inline const EventModeId st_ToTreatment{ L"unitoffice.departure.to-treatment" };
            inline const EventModeId st_ToAnnualLeave{ L"unitoffice.departure.to-annual-leave" };
            inline const EventModeId st_ToMedicalLeave{ L"unitoffice.departure.to-medical-leave" };
            inline const EventModeId st_ToFamilyLeave{ L"unitoffice.departure.to-family-leave" };
        } // namespace departure

        namespace statuschange {
            inline const EventModeId st_MedicalLeaveToTreatment{ L"unitoffice.status.medical-leave-to-treatment" };
            inline const EventModeId st_TreatmentToMedicalLeave{ L"unitoffice.status.treatment-to-medical-leave" };
            inline const EventModeId st_MedicalLeaveToHospital{ L"unitoffice.status.medical-leave-to-hospital" };
            inline const EventModeId st_AwolToBusinessTrip{ L"unitoffice.status.awol-to-business-trip" };
        } // namespace statuschange
    } // namespace modes

    struct EventModeDefinition {
        EventModeId id;
        enums::EventModeSet set;
        enums::EventModeGroup group;
        std::vector<enums::GroupId> formGroups;
        std::wstring previewTemplateId;
    };

    class EventModeCatalog {
    public:
        EventModeCatalog();

        //
        // Api
        //
        const std::vector<EventModeDefinition>& Modes() const noexcept;
        const EventModeDefinition& Find(const EventModeId& eventModeId) const;

    private:
        std::vector<EventModeDefinition> modes;
    };
}