#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include "LookupTable.p.h"

#include <stop_token>

namespace unitoffice::personaleventsbuilder::core {
    struct CandidateLookup {
        const std::wstring* trigger{};
        std::wstring CandidateRecord::*column{};

        bool TriggersSearch(const std::wstring& field) const noexcept {
            return this->trigger == &field;
        }

        static CandidateLookup st_Resolve(const model::EventDraft& eventDraft, const std::wstring& field) noexcept;
        static std::vector<CandidateRecord> st_Find(const LookupTable& lookupTable, const std::wstring& text, std::stop_token stopToken);
    };
}