#pragma once
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct EventModeId {
        std::wstring value;
        bool operator==(const EventModeId&) const = default;
    };

    namespace modes::arrival {
        inline const EventModeId FromTreatment{L"unitoffice.arrival.from-treatment"};
        inline const EventModeId FromAnnualLeave{L"unitoffice.arrival.from-annual-leave"};
        inline const EventModeId FromMedicalLeave{L"unitoffice.arrival.from-medical-leave"};
        inline const EventModeId FromFamilyLeave{L"unitoffice.arrival.from-family-leave"};
    }

    namespace modes::departure {
        inline const EventModeId ToTreatment{L"unitoffice.departure.to-treatment"};
        inline const EventModeId ToAnnualLeave{L"unitoffice.departure.to-annual-leave"};
        inline const EventModeId ToMedicalLeave{L"unitoffice.departure.to-medical-leave"};
        inline const EventModeId ToFamilyLeave{L"unitoffice.departure.to-family-leave"};
    }

    namespace modes::statuschange {
        inline const EventModeId MedicalLeaveToTreatment{L"unitoffice.status.medical-leave-to-treatment"};
        inline const EventModeId TreatmentToMedicalLeave{L"unitoffice.status.treatment-to-medical-leave"};
        inline const EventModeId MedicalLeaveToHospital{L"unitoffice.status.medical-leave-to-hospital"};
        inline const EventModeId AwolToBusinessTrip{L"unitoffice.status.awol-to-business-trip"};
    }

    enum class EventModeGroup {
        Arrival = 0,
        Departure = 1,
        StatusChange = 2
    };
    enum class EventModeSet {
        Base = 0,
        Extended = 1
    };

    struct EventModeDefinition {
        EventModeId id;
        EventModeGroup group;
        EventModeSet set;
        std::wstring formProfileName;
    };

    class EventModeCatalog {
    public:
        EventModeCatalog();
        const std::vector<EventModeDefinition>& Modes() const noexcept;
        const EventModeDefinition& Find(const EventModeId& eventModeId) const;
        void AddModes(const std::vector<EventModeDefinition>& definitions);

    private:
        std::vector<EventModeDefinition> modes;
    };
}