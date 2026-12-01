#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() = default;

    unitoffice::excel::core::Table EventBuilder::GetCandidateTable() const {
        return unitoffice::excel::core::Table({
            {.cells = {L"ПІБ", L"Звання", L"№ документа", L"Дата документа"}},
            {.cells = {L"Коваленко Олена Іванівна", L"Сержант", L"ТЕСТ-001", L"01.12.2026"}},
            {.cells = {L"Бондар Андрій Петрович", L"Солдат", L"ТЕСТ-002", L"02.12.2026"}},
            {.cells = {L"Мельник Ірина Олегівна", L"Лейтенант", L"ТЕСТ-003", L"03.12.2026"}}
        });
    }

    ResolvedForm EventBuilder::ResolveFormLayout(const FormTemplate& formTemplate) const {
        return formTemplate.Resolve(this->eventForm, EventForm::Features(this->SelectedMode().formProfileName));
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