#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormLayout.h"
#include "EventModeCatalog.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        //
        // Api
        //
        unitoffice::excel::core::Table<std::wstring> GetCandidateTable() const;
        presentation::forms::FormLayout GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode = modes::arrival::st_FromMedicalLeave;
        EventModeCatalog eventModeCatalog;
    };
}