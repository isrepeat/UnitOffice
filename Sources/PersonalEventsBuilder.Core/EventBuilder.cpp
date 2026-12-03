#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() {
        this->eventForm.ResetAdditionalDocuments(this->SelectedMode().form.additionalDocuments);
    }

    //
    // Api
    //
    model::ResolvedForm EventBuilder::ResolveFormLayout(const FormTemplate& formTemplate) const {
        return formTemplate.Resolve(this->eventForm, this->SelectedMode().form);
    }

    unitoffice::excel::core::Table<std::wstring> EventBuilder::GetCandidateTable() const {
        return unitoffice::excel::core::Table<std::wstring>::st_FromRows(
            {L"Name", L"Rank"},
            {
                {L"Olena Kovalenko", L"Sergeant"},
                {L"Andrii Bondar", L"Private"},
            }
        );
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    bool EventBuilder::CanAddAdditionalDocument() const {
        return this->SelectedMode().form.additionalDocuments.has_value();
    }

    bool EventBuilder::AddAdditionalDocument() {
        if (!this->CanAddAdditionalDocument()) {
            return false;
        }
        this->eventForm.AddAdditionalDocument(L"");
        return true;
    }

    bool EventBuilder::RemoveAdditionalDocument(int documentId) {
        return this->CanAddAdditionalDocument() && this->eventForm.RemoveAdditionalDocument(documentId);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& eventModeDefinition = this->eventModeCatalog.Find(eventModeId);
        if (this->selectedMode != eventModeDefinition.id) {
            this->eventForm.ResetAdditionalDocuments(eventModeDefinition.form.additionalDocuments);
        }
        this->selectedMode = eventModeDefinition.id;
    }
}