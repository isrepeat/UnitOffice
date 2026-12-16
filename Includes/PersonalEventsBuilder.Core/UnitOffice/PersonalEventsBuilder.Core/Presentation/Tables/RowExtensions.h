#pragma once
#include <variant>
#include <string>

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
}