#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Document.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Hospital.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Personal.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Report.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::preview {
    struct RenderContext {
        data::Report report;
        std::wstring eventDate;
        data::Document primaryDocument;
        data::Hospital hospital;
        data::Personal person;
        std::vector<data::Document> documents;
    };
}