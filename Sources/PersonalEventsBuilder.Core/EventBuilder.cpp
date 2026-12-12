#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <stdexcept>
#include <utility>
#include <span>

#define UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS 0

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() {
        this->SelectMode(this->selectedMode);
    }

    //
    // Api
    //
    const presentation::forms::FormLayout_t& EventBuilder::GetFormLayout() const {
        return this->modesById.at(this->selectedMode.value).layout;
    }

    static std::span<const CandidateRecord> st_Candidates() {
        // Образцы данных для текущего прототипа рабочего пространства.
        static const CandidateRecord candidates[] = {
            {
                .name = L"Дмитро Бондар",
                .rank = L"солдат",
                .documentType = L"Довідка ВЛК",
                .sourcePlace = L"Київ",
                .eventPlace = L"Львів",
                .arrivalDate = L"07.12",
#if UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS
                .extensions = {
                    DeparturePlace{ .name = L"Київ" },
                    ActingDuty{ .position = L"нач. відділу" },
                    ReportingPerson{ .name = L"І. Мельник", .rank = L"сержант" },
                    CandidateDocument{ .kind = L"Довідка ВЛК", .number = L"41", .date = L"05.12" },
                    CandidateDocument{ .kind = L"Медична карта", .number = L"18", .date = L"06.12" },
                    CandidateDocument{ .kind = L"Направлення", .number = L"27", .date = L"02.12" },
                    CandidateDocument{ .kind = L"Виписка", .number = L"63", .date = L"05.12" },
                    CandidateDocument{ .kind = L"Рапорт", .number = L"12", .date = L"06.12" },
                    CandidateDocument{ .kind = L"Витяг з наказу", .number = L"54", .date = L"07.12" },
                },
#endif
            },
            {
                .name = L"Андрій Мельник",
                .rank = L"солдат",
                .sourcePlace = L"Одеса",
                .eventPlace = L"Львів",
                .arrivalDate = L"08.12",
#if UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS
                .extensions = {
                    DeparturePlace{ .name = L"Одеса" },
                    ReportingPerson{ .name = L"О. Коваль", .rank = L"сержант" },
                },
#endif
            },
            {
                .name = L"Олексій Кравець",
                .rank = L"солдат",
                .sourcePlace = L"Суми",
            },
            {
                .name = L"Олена Коваль",
                .rank = L"сержант",
                .documentType = L"Наказ",
                .eventPlace = L"Львів",
                .arrivalDate = L"09.12",
#if UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS
                .extensions = {
                    ActingDuty{ .position = L"командир" },
                    CandidateDocument{ .kind = L"Наказ", .number = L"52", .date = L"08.12" },
                },
#endif
            },
            {
                .name = L"Марія Савчук",
                .rank = L"лейтенант",
                .eventPlace = L"Луцьк",
            },
        };
#undef UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS
        return candidates;
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> EventBuilder::GetCandidateLayout() const {
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(this->GetFormLayout(), st_Candidates());
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    const model::EventDraft& EventBuilder::Draft() const {
        return *this->modesById.at(this->selectedMode.value).eventDraft;
    }

    void EventBuilder::ApplyCandidate(std::size_t index) {
        const auto candidates = st_Candidates();
        if (index >= candidates.size()) {
            throw std::out_of_range("Invalid candidate index");
        }
        auto& state = this->modesById.at(this->selectedMode.value);
        std::vector<std::shared_ptr<presentation::forms::FieldValue>> changed;
        for (const auto& [fieldValue, member] : state.targets) {
            if (fieldValue->Set(member ? candidates[index].*member : std::wstring{})) {
                changed.push_back(fieldValue);
            }
        }

        // Все поля обновлены до первого уведомления представления.
        for (const auto& fieldValue : changed) {
            fieldValue->Notify();
        }
    }

    void EventBuilder::AddDocument() {
        this->modesById.at(this->selectedMode.value).AddDocument();
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        if (!this->modesById.contains(mode.id.value)) {
            ModeState state;
            state.layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
            state.BindFields(state.layout, 0, state.eventDraft->primaryDocument);
            for (const auto group : mode.formGroups) {
                if (group == enums::GroupId::FormExDocument) {
                    state.AddDocument();
                }
            }
            this->modesById.emplace(mode.id.value, std::move(state));
        }
        this->selectedMode = mode.id;
    }

    void EventBuilder::ModeState::AddDocument() {
        auto nextLayout = this->layout;
        presentation::workspace::WorkspacePresentation::st_AppendDocument(nextLayout);
        auto& document = this->eventDraft->documents.emplace_back();
        try {
            this->BindFields(nextLayout, this->layout.entries.size(), document);
        } catch (...) {
            this->eventDraft->documents.pop_back();
            throw;
        }
        this->layout = std::move(nextLayout);
    }

    void EventBuilder::ModeState::BindFields(presentation::forms::FormLayout_t& layout, std::size_t first, model::Document& document) {
        // Адреса полей сохраняются при добавлении документов в конец deque.
        std::map<std::wstring*, std::shared_ptr<presentation::forms::FieldValue>> values;
        for (auto index = first; index < layout.entries.size(); ++index) {
            auto* field = std::get_if<presentation::forms::FormFieldDesc>(&layout.entries[index].region.data);
            if (!field) {
                continue;
            }
            auto& value = field->fieldBinding.resolve(*this->eventDraft, document);
            auto& fieldValue = values[&value];
            if (!fieldValue) {
                fieldValue = std::make_shared<presentation::forms::FieldValue>(std::shared_ptr<std::wstring>{ this->eventDraft, &value });
                if (!field->isReadOnly && field->placement != enums::Placement::Below) {
                    this->targets.push_back({ fieldValue, field->fieldBinding.candidate });
                }
            }
            field->fieldValue = fieldValue;
        }
    }
}