#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "EventModeCatalog.h"

#include <string_view>

namespace unitoffice::personaleventsbuilder::core {
    // Каркас формирования персональных событий.
    class EventBuilder {
    public:
        EventBuilder();

        unitoffice::excel::core::Table GetCandidateTable() const;

        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

        std::wstring_view GetMessage() const noexcept;

    private:
        EventModeCatalog eventModeCatalog;
        EventModeId selectedMode = modes::arrival::FromMedicalLeave;
    };
}