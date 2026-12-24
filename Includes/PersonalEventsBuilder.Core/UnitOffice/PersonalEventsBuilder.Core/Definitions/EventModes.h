#pragma once
#include "../Modes/EventModeId.h"

namespace unitoffice::personaleventsbuilder::core {
    struct Modes {
        struct Arrival {
            static inline const EventModeId st_FromTreatment{ L"unitoffice.arrival.from-treatment" };
            static inline const EventModeId st_FromAnnualLeave{ L"unitoffice.arrival.from-annual-leave" };
            static inline const EventModeId st_FromMedicalLeave{ L"unitoffice.arrival.from-medical-leave" };
            static inline const EventModeId st_FromFamilyLeave{ L"unitoffice.arrival.from-family-leave" };
        };

        struct Departure {
            static inline const EventModeId st_ToTreatment{ L"unitoffice.departure.to-treatment" };
            static inline const EventModeId st_ToAnnualLeave{ L"unitoffice.departure.to-annual-leave" };
            static inline const EventModeId st_ToMedicalLeave{ L"unitoffice.departure.to-medical-leave" };
            static inline const EventModeId st_ToFamilyLeave{ L"unitoffice.departure.to-family-leave" };
        };

        struct StatusChange {
            static inline const EventModeId st_MedicalLeaveToTreatment{ L"unitoffice.status.medical-leave-to-treatment" };
            static inline const EventModeId st_TreatmentToMedicalLeave{ L"unitoffice.status.treatment-to-medical-leave" };
            static inline const EventModeId st_MedicalLeaveToHospital{ L"unitoffice.status.medical-leave-to-hospital" };
            static inline const EventModeId st_AwolToBusinessTrip{ L"unitoffice.status.awol-to-business-trip" };
        };
    };
}