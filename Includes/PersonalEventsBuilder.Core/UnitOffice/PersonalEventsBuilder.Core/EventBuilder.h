#pragma once
#include "EventModeCatalog.h"
#include "CandidateTable.h"
#include "FormTemplate.h"

namespace unitoffice::personaleventsbuilder::core {
    // Каркас формирования персональных событий.
    class EventBuilder {
    public:
        EventBuilder();

        const CandidateTable& GetCandidateTable() const noexcept;

        model::ResolvedForm ResolveFormLayout(const FormTemplate& formTemplate) const;

        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        bool CanAddAdditionalDocument() const;
        bool AddAdditionalDocument();
        bool RemoveAdditionalDocument(int documentId);
        void SelectMode(const EventModeId& eventModeId);

    private:
        EventForm eventForm;
        EventModeId selectedMode = modes::arrival::FromMedicalLeave;
        CandidateTable candidateTable;
        EventModeCatalog eventModeCatalog;
    };
}