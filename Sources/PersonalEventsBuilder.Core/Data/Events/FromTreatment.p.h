#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Document.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Hospital.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Personal.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Report.h"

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