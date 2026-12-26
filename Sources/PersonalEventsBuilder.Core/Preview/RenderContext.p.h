#pragma once
#include "../Data/Document.p.h"
#include "../Data/Hospital.p.h"
#include "../Data/Personal.p.h"
#include "../Data/Report.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/GridLayoutTypes.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::data {
    class Declensions;
}

namespace unitoffice::personaleventsbuilder::core::preview {
    struct RenderContext {
        data::Report report;
        std::wstring eventDate;
        data::Document primaryDocument;
        data::Hospital hospital;
        data::Personal person;
        std::vector<data::Document> documents;

        static RenderContext st_FromTreatment(const presentation::layout::GridLayout_t& formLayout, const data::Declensions* declensions);
    };
}