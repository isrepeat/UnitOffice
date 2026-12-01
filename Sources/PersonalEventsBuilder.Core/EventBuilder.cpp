#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder()
        : candidateTable{
            unitoffice::excel::core::Table({
                {.cells = {L"№ документа", L"Дата документа", L"ПІБ", L"Звання"}},
                {.cells = {L"ТЕСТ-001", L"01.12.2026", L"Коваленко Олена Іванівна", L"Сержант"}},
                {.cells = {L"ТЕСТ-002", L"02.12.2026", L"Бондар Андрій Петрович", L"Солдат"}},
                {.cells = {L"ТЕСТ-003", L"03.12.2026", L"Мельник Ірина Олегівна", L"Лейтенант"}}
            }),
            {
                model::CandidateColumnDefinition{ L"document.number", L"document.number" },
                model::CandidateColumnDefinition{ L"document.date", L"document.date" },
                model::CandidateColumnDefinition{ L"person.fullName", L"person.fullName" },
                model::CandidateColumnDefinition{ L"person.rank", L"person.rank" }
            }
        } {
    }

    const CandidateTable& EventBuilder::GetCandidateTable() const noexcept {
        return this->candidateTable;
    }

    model::ResolvedForm EventBuilder::ResolveFormLayout(const FormTemplate& formTemplate) const {
        return formTemplate.Resolve(this->eventForm, EventForm::st_GetFeaturesForProfile(this->SelectedMode().formProfileName));
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        this->selectedMode = this->eventModeCatalog.Find(eventModeId).id;
    }

    std::wstring_view EventBuilder::GetMessage() const noexcept {
        return L"Hello, World!";
    }
}