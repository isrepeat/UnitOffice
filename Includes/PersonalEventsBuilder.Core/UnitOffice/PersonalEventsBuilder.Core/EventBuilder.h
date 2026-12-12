#pragma once
#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormModel.h"
#include "EventModeCatalog.h"

#include <variant>
#include <string>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        const presentation::forms::FormLayout_t& GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode = modes::statuschange::st_TreatmentToMedicalLeave;
        EventModeCatalog eventModeCatalog;
        std::map<std::wstring, presentation::forms::FormLayout_t> formLayouts;
    };
}