#pragma once
#include "DeclinableText.h"

#include <string>
#include <deque>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Person {
        DeclinableText rank;
        DeclinableText fullName;
        std::wstring taxId;
        std::wstring positionCode;
        DeclinableText positionTitle;
    };

    struct Report {
        Person author;
        std::wstring incomingNumber;
        std::wstring incomingDate;
    };

    struct Hospital {
        DeclinableText name;
        std::wstring shortName;
    };

    struct Document {
        std::wstring type;
        std::wstring number;
        std::wstring date;
    };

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