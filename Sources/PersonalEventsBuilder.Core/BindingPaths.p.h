#pragma once
#include <UnitOffice/Bindings.Core/Path.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Model/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/CandidateRecord.h"

namespace unitoffice::personaleventsbuilder::core::bindings {
    namespace bind = unitoffice::bindings::core;

    inline constexpr auto eventDraft = bind::root<model::EventDraft>();
    inline constexpr auto document = bind::root<model::Document>();
    inline constexpr auto candidateRecord = bind::root<CandidateRecord>();
}