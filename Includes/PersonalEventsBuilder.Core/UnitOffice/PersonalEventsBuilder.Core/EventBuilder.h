#pragma once
#include "EventModeCatalog.h"
#include "CandidateTable.h"
#include "FormTemplate.h"

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        CandidateTable BuildCandidateTable(const model::ResolvedForm& resolvedForm) const;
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
        EventModeCatalog eventModeCatalog;
    };
}