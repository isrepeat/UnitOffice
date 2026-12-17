#pragma once
#include "Presentation/Forms/FormModel.h"
#include "EventModeCatalog.h"

#include <string>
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
        const presentation::forms::FormLayout_t& GetFormLayout() const;
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::map<std::wstring, presentation::forms::FormLayout_t> layouts;
    };
}