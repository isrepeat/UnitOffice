#pragma once
#include "../Enums/EventModeGroup.h"
#include "../Enums/EventModeSet.h"
#include "../Enums/GroupId.h"

#include "EventModeId.h"

#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    struct EventModeDefinition {
        EventModeId id;
        std::wstring previewTemplateId;
        enums::EventModeSet set;
        enums::EventModeGroup group;
        std::vector<enums::GroupId> formGroups;
        std::vector<enums::GroupId> candidatesTableGroups{ enums::GroupId::Candidates };
    };
}