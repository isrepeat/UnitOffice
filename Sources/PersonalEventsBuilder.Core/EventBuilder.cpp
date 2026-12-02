#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        const unitoffice::excel::core::Table& CandidateSource(const EventModeId& eventModeId) {
            using Table = unitoffice::excel::core::Table;
            static const Table fromTreatment({
                {{L"person.fullName", L"document.number", L"person.rank", L"document.date"}},
                {{L"Коваленко Олена Іванівна", L"ВИП-101", L"Сержант", L"01.12.2026"}},
                {{L"Бондар Андрій Петрович", L"ВИП-102", L"Солдат", L"02.12.2026"}}
            });
            static const Table toTreatment({
                {{L"person.rank", L"person.fullName", L"document.number", L"document.date"}},
                {{L"Капітан", L"Левченко Ірина Олегівна", L"НАП-201", L"03.12.2026"}}
            });
            static const Table toMedicalLeave({
                {{L"document.date", L"person.rank", L"document.number", L"person.fullName"}},
                {{L"04.12.2026", L"Лейтенант", L"ВЛК-301", L"Мельник Ігор Васильович"}},
                {{L"05.12.2026", L"Солдат", L"ВЛК-302", L"Романюк Марія Іванівна"}},
                {{L"06.12.2026", L"Сержант", L"ВЛК-303", L"Кравчук Олексій Юрійович"}}
            });
            static const Table defaults({
                {{L"document.number", L"document.date", L"person.fullName", L"person.rank"}},
                {{L"ТЕСТ-001", L"01.12.2026", L"Коваленко Олена Іванівна", L"Сержант"}},
                {{L"ТЕСТ-002", L"02.12.2026", L"Бондар Андрій Петрович", L"Солдат"}},
                {{L"ТЕСТ-003", L"03.12.2026", L"Мельник Ірина Олегівна", L"Лейтенант"}}
            });
            if (eventModeId == modes::arrival::FromTreatment) {
                return fromTreatment;
            }
            if (eventModeId == modes::departure::ToTreatment) {
                return toTreatment;
            }
            if (eventModeId == modes::statuschange::TreatmentToMedicalLeave) {
                return toMedicalLeave;
            }
            return defaults;
        }
    }

    EventBuilder::EventBuilder() {
        this->eventForm.ResetAdditionalDocuments(this->SelectedMode().form.additionalDocuments);
    }

    //
    // Api
    //
    CandidateTable EventBuilder::BuildCandidateTable(const model::ResolvedForm& resolvedForm) const {
        return CandidateTable(resolvedForm.mainColumns, details::CandidateSource(this->selectedMode));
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