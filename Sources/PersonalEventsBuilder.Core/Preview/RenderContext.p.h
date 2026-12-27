#pragma once
#include "../Data/Document.p.h"
#include "../Data/Hospital.p.h"
#include "../Data/Personal.p.h"
#include "../Data/Report.p.h"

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