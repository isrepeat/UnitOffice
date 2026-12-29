#pragma once
#include "Document.h"
#include "Hospital.h"
#include "Personal.h"
#include "Report.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    struct EventData {
        Report report;
        Document primaryDocument;
        Hospital hospital;
        Personal person;
        std::wstring eventPlace;
        std::wstring arrivalDate;
        std::wstring departureDate;
        std::wstring departureTerm;
        std::wstring statusChangeDate;
        std::vector<Document> documents;

        bool operator==(const EventData&) const = default;
    };
}