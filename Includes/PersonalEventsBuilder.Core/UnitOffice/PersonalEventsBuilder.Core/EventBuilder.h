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
        const model::EventDraft& Draft() const;
        const std::wstring& GetFieldValue(const EventModeId& eventModeId, presentation::grid::RegionKey regionKey) const;
        void SetFieldValue(const EventModeId& eventModeId, presentation::grid::RegionKey regionKey, std::wstring value);
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventModeId selectedMode = modes::statuschange::st_TreatmentToMedicalLeave;
        EventModeCatalog eventModeCatalog;
        struct ModeState {
            model::EventDraft eventDraft;
            presentation::forms::FormLayout_t layout;

            const presentation::forms::FormFieldDesc& Field(presentation::grid::RegionKey regionKey) const;
        };
        std::map<std::wstring, ModeState> modesById;
    };
}