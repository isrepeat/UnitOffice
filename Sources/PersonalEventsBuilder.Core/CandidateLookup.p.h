#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include "LookupTable.p.h"

#include <stop_token>

namespace unitoffice::personaleventsbuilder::core {
    struct CandidateLookup {
        static std::vector<CandidateRecord> st_Find(const LookupTable& lookupTable, const std::wstring& text, std::stop_token stopToken);
    };
}