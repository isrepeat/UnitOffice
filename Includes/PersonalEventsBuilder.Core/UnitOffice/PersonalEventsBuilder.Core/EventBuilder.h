#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "EventModeCatalog.h"
#include "FormTemplate.h"

#include <string_view>

namespace unitoffice::personaleventsbuilder::core {
    // Каркас формирования персональных событий.
    class EventBuilder {
    public:
        EventBuilder();

        unitoffice::excel::core::Table GetCandidateTable() const;

        ResolvedForm ResolveFormLayout(const FormTemplate& formTemplate) const;

        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

        std::wstring_view GetMessage() const noexcept;

    private:
        EventForm eventForm;
        EventModeCatalog eventModeCatalog;
        EventModeId selectedMode = modes::arrival::FromMedicalLeave;
    };
}