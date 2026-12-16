#pragma once
#include <UnitOffice/Reflaction.Core/Path.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateGroup.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    namespace refl = unitoffice::reflaction::core;

    inline constexpr refl::Path personPath{ &model::EventDraft::person };
    inline constexpr refl::Path reportPath{ &model::EventDraft::report };
    inline constexpr auto authorPath = reportPath / &model::Report::author;
    inline constexpr refl::Path hospitalPath{ &model::EventDraft::hospital };

    template<enums::CandidateGroup Group>
    consteval auto candidateTarget() {
        if constexpr (Group == enums::CandidateGroup::Person) {
            return personPath;
        } else if constexpr (Group == enums::CandidateGroup::ReportAuthor) {
            return authorPath;
        } else {
            static_assert(Group == enums::CandidateGroup::Hospital);
            return hospitalPath;
        }
    }
}