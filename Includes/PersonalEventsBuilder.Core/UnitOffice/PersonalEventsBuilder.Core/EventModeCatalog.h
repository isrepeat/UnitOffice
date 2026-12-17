#pragma once
#include "EventModeDefinition.h"
#include "EventModes.h"

#include <vector>

namespace unitoffice::personaleventsbuilder::core {
    class EventModeCatalog {
    public:
        EventModeCatalog();

        //
        // Api
        //
        const std::vector<EventModeDefinition>& Modes() const noexcept;
        const EventModeDefinition& Find(const EventModeId& eventModeId) const;

    private:
        std::vector<EventModeDefinition> modes;
    };
}