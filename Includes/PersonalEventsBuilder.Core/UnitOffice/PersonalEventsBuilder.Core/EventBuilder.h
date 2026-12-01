#pragma once
#include "EventModeCatalog.h"
#include "CandidateTable.h"
#include "FormTemplate.h"

#include <string_view>

namespace unitoffice::personaleventsbuilder::core {
    // Каркас формирования персональных событий.
    class EventBuilder {
    public:
        EventBuilder();

        const CandidateTable& GetCandidateTable() const noexcept;

        model::ResolvedForm ResolveFormLayout(const FormTemplate& formTemplate) const;

        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        void SelectMode(const EventModeId& eventModeId);

        std::wstring_view GetMessage() const noexcept;

    private:
        EventForm eventForm;
        EventModeId selectedMode = modes::arrival::FromMedicalLeave;
        CandidateTable candidateTable;
        EventModeCatalog eventModeCatalog;
    };
}