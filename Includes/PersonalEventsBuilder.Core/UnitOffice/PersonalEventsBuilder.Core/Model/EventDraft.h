#pragma once
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::model {
    struct Person {
        std::wstring rank;
        std::wstring fullName;
        std::wstring taxId;
        std::wstring positionCode;
        std::wstring positionTitle;
    };

    struct Report {
        Person author;
        std::wstring incomingNumber;
        std::wstring incomingDate;
    };

    struct Hospital {
        std::wstring name;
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
        std::vector<Document> documents;
    };
}