#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "EventModeCatalog.h"
#include "FormTemplate.h"

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        model::ResolvedForm ResolveFormLayout(const FormTemplate& formTemplate) const;
        unitoffice::excel::core::Table<std::wstring> GetCandidateTable() const;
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