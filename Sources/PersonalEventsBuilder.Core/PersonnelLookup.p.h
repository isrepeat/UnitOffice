#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

#include "PersonnelTable.p.h"

#include <stop_token>

namespace unitoffice::personaleventsbuilder::core {
    struct PersonnelLookup {
        const model::Person* person{};
        std::wstring CandidateRecord::*column{};

        bool TriggersSearch() const noexcept {
            return this->column == &CandidateRecord::name;
        }

        static PersonnelLookup st_Resolve(const model::EventDraft& eventDraft, const std::wstring& field) noexcept;
        static std::vector<CandidateRecord> st_Find(const PersonnelTable& personnelTable, const std::wstring& text, std::stop_token stopToken);
    };
}