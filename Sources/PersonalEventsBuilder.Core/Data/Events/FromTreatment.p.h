#pragma once
#include "../Document.p.h"
#include "../Hospital.p.h"
#include "../Personal.p.h"
#include "../Report.p.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data::events {
    struct FromTreatment {
        Report report;
        Hospital hospital;
        Personal person;
        Document primaryDocument;
        std::wstring arrivalDate;
        std::vector<Document> documents;
    };
}