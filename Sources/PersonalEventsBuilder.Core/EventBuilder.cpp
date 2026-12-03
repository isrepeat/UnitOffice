#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include <map>

namespace unitoffice::personaleventsbuilder::core {
    namespace details {
        using CandidateRecord = std::map<std::wstring, std::wstring>;

        const std::vector<CandidateRecord>& CandidateSource(const EventModeId& eventModeId) {
            static const std::vector<CandidateRecord> fromTreatment{
                {
                    { L"person.fullName", L"Коваленко Олена Іванівна" },
                    { L"document.number", L"ВИП-101" },
                    { L"person.rank", L"Сержант" },
                    { L"document.date", L"01.12.2026" }
                },
                {
                    { L"person.fullName", L"Бондар Андрій Петрович" },
                    { L"document.number", L"ВИП-102" },
                    { L"person.rank", L"Солдат" },
                    { L"document.date", L"02.12.2026" }
                }
            };
            static const std::vector<CandidateRecord> toTreatment{
                {
                    { L"person.rank", L"Капітан" },
                    { L"person.fullName", L"Левченко Ірина Олегівна" },
                    { L"document.number", L"НАП-201" },
                    { L"document.date", L"03.12.2026" }
                }
            };
            static const std::vector<CandidateRecord> toMedicalLeave{
                {
                    { L"document.date", L"04.12.2026" },
                    { L"person.rank", L"Лейтенант" },
                    { L"document.number", L"ВЛК-301" },
                    { L"person.fullName", L"Мельник Ігор Васильович" }
                },
                {
                    { L"document.date", L"05.12.2026" },
                    { L"person.rank", L"Солдат" },
                    { L"document.number", L"ВЛК-302" },
                    { L"person.fullName", L"Романюк Марія Іванівна" }
                },
                {
                    { L"document.date", L"06.12.2026" },
                    { L"person.rank", L"Сержант" },
                    { L"document.number", L"ВЛК-303" },
                    { L"person.fullName", L"Кравчук Олексій Юрійович" }
                }
            };
            static const std::vector<CandidateRecord> defaults{
                {
                    { L"document.number", L"ТЕСТ-001" },
                    { L"document.date", L"01.12.2026" },
                    { L"person.fullName", L"Коваленко Олена Іванівна" },
                    { L"person.rank", L"Сержант" }
                },
                {
                    { L"document.number", L"ТЕСТ-002" },
                    { L"document.date", L"02.12.2026" },
                    { L"person.fullName", L"Бондар Андрій Петрович" },
                    { L"person.rank", L"Солдат" }
                },
                {
                    { L"document.number", L"ТЕСТ-003" },
                    { L"document.date", L"03.12.2026" },
                    { L"person.fullName", L"Мельник Ірина Олегівна" },
                    { L"person.rank", L"Лейтенант" }
                }
            };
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
    unitoffice::excel::core::Table<model::EventColumnMetadata> EventBuilder::BuildCandidateTable(const model::ResolvedForm& resolvedForm) const {
        // Горизонтальные поля формы задают порядок и подписи колонок.
        std::vector<model::EventColumnMetadata> columns;
        for (const auto& [start, formColumn] : resolvedForm.mainColumns) {
            columns.push_back({ formColumn.fieldId, formColumn.captionResourceKey });
        }

        // Каждая запись режима даёт одну строку в порядке выбранных полей.
        std::vector<unitoffice::excel::core::Table<model::EventColumnMetadata>::Row> rows;
        for (const auto& candidateRecord : details::CandidateSource(this->selectedMode)) {
            auto& row = rows.emplace_back();
            row.reserve(columns.size());
            for (const auto& column : columns) {
                const auto value = candidateRecord.find(column.fieldId);
                row.push_back(value == candidateRecord.end() ? L"" : value->second);
            }
        }
        return unitoffice::excel::core::Table<model::EventColumnMetadata>::st_FromRows(std::move(columns), std::move(rows));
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