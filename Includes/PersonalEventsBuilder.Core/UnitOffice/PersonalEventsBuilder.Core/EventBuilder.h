#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "EventModeCatalog.h"
#include "GridLayout.h"

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        //
        // Api
        //
        unitoffice::excel::core::Table<std::wstring> GetCandidateTable() const;
        GridLayout GetFormLayout() const;
        GridLayout GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode = modes::arrival::st_FromMedicalLeave;
        EventModeCatalog eventModeCatalog;
    };
}