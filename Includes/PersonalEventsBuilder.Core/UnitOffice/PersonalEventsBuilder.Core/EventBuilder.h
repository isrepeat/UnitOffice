#pragma once
#include "Presentation/Workspace/WorkspaceLayout.h"
#include "EventModeCatalog.h"

#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        const EventModeCatalog& Catalog() const noexcept;
        const EventModeDefinition& SelectedMode() const;
        const presentation::workspace::WorkspaceLayout& GetWorkspaceLayout() const;
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::map<EventModeId, presentation::workspace::WorkspaceLayout> mapEventModeIdToWorkspaceLayout;
    };
}