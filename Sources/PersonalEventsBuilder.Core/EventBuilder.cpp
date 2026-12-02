#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder()
        : candidateTable{
            unitoffice::excel::core::Table({
               unitoffice::excel::core::Table::Row{ .cells = { L"№ документа", L"Дата документа", L"ПІБ", L"Звання" } },
               unitoffice::excel::core::Table::Row{ .cells = { L"ТЕСТ-001", L"01.12.2026", L"Коваленко Олена Іванівна", L"Сержант" } },
               unitoffice::excel::core::Table::Row{ .cells = { L"ТЕСТ-002", L"02.12.2026", L"Бондар Андрій Петрович", L"Солдат" } },
               unitoffice::excel::core::Table::Row{ .cells = { L"ТЕСТ-003", L"03.12.2026", L"Мельник Ірина Олегівна", L"Лейтенант" } }
            }),
            {
                model::CandidateColumnDefinition{ L"document.number", L"document.number" },
                model::CandidateColumnDefinition{ L"document.date", L"document.date" },
                model::CandidateColumnDefinition{ L"person.fullName", L"person.fullName" },
                model::CandidateColumnDefinition{ L"person.rank", L"person.rank" }
            }
        } {
        this->eventForm.ResetAdditionalDocuments(this->SelectedMode().form.additionalDocuments);
    }

    //
    // Api
    //
    const CandidateTable& EventBuilder::GetCandidateTable() const noexcept {
        return this->candidateTable;
    }

    model::ResolvedForm EventBuilder::ResolveFormLayout(const FormTemplate& formTemplate) const {
        return formTemplate.Resolve(this->eventForm, this->SelectedMode().form);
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