#pragma once
#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormLayout.h"
#include "EventModeCatalog.h"

#include <variant>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        const presentation::forms::FormLayout& GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode = modes::arrival::st_FromMedicalLeave;
        EventModeCatalog eventModeCatalog;
        presentation::forms::FormLayout formLayout;
    };
}