#pragma once
#include "Model/FormGroupId.h"

#include <optional>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct EventModeId {
        std::wstring value;
        bool operator==(const EventModeId&) const = default;
    };

    namespace modes {
        namespace arrival {
            inline const EventModeId FromTreatment{ L"unitoffice.arrival.from-treatment" };
            inline const EventModeId FromAnnualLeave{ L"unitoffice.arrival.from-annual-leave" };
            inline const EventModeId FromMedicalLeave{ L"unitoffice.arrival.from-medical-leave" };
            inline const EventModeId FromFamilyLeave{ L"unitoffice.arrival.from-family-leave" };
        } // namespace arrival

        namespace departure {
            inline const EventModeId ToTreatment{ L"unitoffice.departure.to-treatment" };
            inline const EventModeId ToAnnualLeave{ L"unitoffice.departure.to-annual-leave" };
            inline const EventModeId ToMedicalLeave{ L"unitoffice.departure.to-medical-leave" };
            inline const EventModeId ToFamilyLeave{ L"unitoffice.departure.to-family-leave" };
        } // namespace departure

        namespace statuschange {
            inline const EventModeId MedicalLeaveToTreatment{ L"unitoffice.status.medical-leave-to-treatment" };
            inline const EventModeId TreatmentToMedicalLeave{ L"unitoffice.status.treatment-to-medical-leave" };
            inline const EventModeId MedicalLeaveToHospital{ L"unitoffice.status.medical-leave-to-hospital" };
            inline const EventModeId AwolToBusinessTrip{ L"unitoffice.status.awol-to-business-trip" };
        } // namespace statuschange
    } // namespace modes

    enum class EventModeGroup {
        Arrival = 0,
        Departure = 1,
        StatusChange = 2
    };
    enum class EventModeSet {
        Base = 0,
        Extended = 1
    };

    enum class DocumentKind {
        MedicalBoardCertificate,
        MedicalCard,
    };

    struct AdditionalDocumentsDefinition {
        std::vector<DocumentKind> initialDocuments;
    };

    struct EventFormDefinition {
        std::vector<model::FormGroupId> additionalGroups;
        std::optional<AdditionalDocumentsDefinition> additionalDocuments;
    };

    struct EventModeDefinition {
        EventModeId id;
        EventModeSet set;
        EventModeGroup group;
        EventFormDefinition form;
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