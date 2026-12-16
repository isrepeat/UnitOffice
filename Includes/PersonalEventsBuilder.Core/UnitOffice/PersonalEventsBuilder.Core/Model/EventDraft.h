#pragma once
#include "Document.h"
#include "Hospital.h"
#include "Person.h"
#include "Report.h"

#include <string>
#include <deque>

namespace unitoffice::personaleventsbuilder::core::model {
    struct EventDraft {
        Person person;
        Report report;
        Hospital hospital;
        std::wstring place;
        std::wstring eventDate;
        std::wstring duration;
        Document primaryDocument;
        std::deque<Document> documents;
    };
}