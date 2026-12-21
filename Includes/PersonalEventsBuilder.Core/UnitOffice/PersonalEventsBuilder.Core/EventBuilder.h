#pragma once
#include "Presentation/Form/FormModel.h"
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
        const presentation::form::FormLayout_t& GetFormLayout() const;
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        struct ModeLayout {
            presentation::form::FormLayout_t formLayout;
        };

        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::map<EventModeId, ModeLayout> mapEventModeIdToModeLayout;
    };
}