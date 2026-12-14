#pragma once
#include <variant>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct CandidateDocument {
        std::wstring kind;
        std::wstring number;
        std::wstring date;
    };

    struct ActingDuty {
        std::wstring position;
    };

    struct ReportingPerson {
        std::wstring name;
        std::wstring rank;
    };

    struct DeparturePlace {
        std::wstring name;
    };

    using CandidateExtension_t = std::variant<CandidateDocument, ActingDuty, ReportingPerson, DeparturePlace>;

    struct CandidateRecord {
        std::wstring name;
        std::wstring rank;
        std::wstring taxId;
        std::wstring positionCode;
        std::wstring positionTitle;
        std::wstring documentType;
        std::wstring sourcePlace;
        std::wstring sourcePlaceShortName;
        std::wstring eventPlace;
        std::wstring arrivalDate;
        std::wstring departureTerm;
        std::wstring statusChangeDate;
        std::vector<CandidateExtension_t> extensions;
    };
}