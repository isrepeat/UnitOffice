#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include <stop_token>

namespace unitoffice::personaleventsbuilder::core {
    struct PersonnelLookup {
        static bool Matches(const model::EventDraft& eventDraft, const std::wstring& field) noexcept;
        static std::wstring CandidateRecord::* Column(const model::EventDraft& eventDraft, const std::wstring& field) noexcept;
        static std::vector<CandidateRecord> Find(const std::wstring& path, const std::wstring& text, std::stop_token stopToken);
    };
}