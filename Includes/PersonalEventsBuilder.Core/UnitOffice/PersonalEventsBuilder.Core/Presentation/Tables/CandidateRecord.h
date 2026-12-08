#pragma once
#include "../../Enums/RegionId.h"
#include "../../Enums/GroupId.h"

#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core::presentation::tables {
    using CandidateValues_t = std::map<enums::RegionId, std::wstring>;

    struct CandidateExtension {
        enums::GroupId group;
        CandidateValues_t values;
    };

    struct CandidateRecord {
        CandidateValues_t values;
        std::vector<CandidateExtension> extensions;
    };
}