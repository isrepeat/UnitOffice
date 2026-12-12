#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <algorithm>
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
        return this->modesById.at(this->selectedMode.value).eventDraft;
    }

    const std::wstring& EventBuilder::GetFieldValue(const EventModeId& eventModeId, presentation::grid::RegionKey regionKey) const {
        const auto& state = this->modesById.at(eventModeId.value);
        return state.Field(regionKey).fieldBinding.read(state.eventDraft, regionKey.group);
    }

    void EventBuilder::SetFieldValue(const EventModeId& eventModeId, presentation::grid::RegionKey regionKey, std::wstring value) {
        auto& state = this->modesById.at(eventModeId.value);
        const auto& field = state.Field(regionKey);
        if (field.isReadOnly) {
            throw std::invalid_argument("Read-only field");
        }
        field.fieldBinding.write(state.eventDraft, regionKey.group) = std::move(value);
    }

    void EventBuilder::ApplyCandidate(std::size_t index) {
        const auto candidates = st_Candidates();
        if (index >= candidates.size()) {
            throw std::out_of_range("Invalid candidate index");
        }
        auto& state = this->modesById.at(this->selectedMode.value);
        for (const auto& [region, key] : state.layout.entries) {
            const auto* field = std::get_if<presentation::forms::FormFieldDesc>(&region.data);
            if (field && !field->isReadOnly && field->placement != enums::Placement::Below) {
                const auto& binding = field->fieldBinding;
                binding.write(state.eventDraft, key.value().group) = binding.candidate ? candidates[index].*binding.candidate : std::wstring{};
            }
        }
    }

    void EventBuilder::AddDocument() {
        auto& state = this->modesById.at(this->selectedMode.value);
        auto layout = state.layout;
        presentation::workspace::WorkspacePresentation::st_AppendDocument(layout);
        state.eventDraft.documents.emplace_back();
        state.layout = std::move(layout);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        if (!this->modesById.contains(mode.id.value)) {
            ModeState state;
            state.eventDraft.documents.resize(std::ranges::count(mode.formGroups, enums::GroupId::FormExDocument));
            state.layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups, state.eventDraft.documents.size());
            this->modesById.emplace(mode.id.value, std::move(state));
        }
        this->selectedMode = mode.id;
    }

    const presentation::forms::FormFieldDesc& EventBuilder::ModeState::Field(presentation::grid::RegionKey regionKey) const {
        const auto* region = this->layout.FindRegion(regionKey);
        const auto* field = region ? std::get_if<presentation::forms::FormFieldDesc>(&region->data) : nullptr;
        if (!field) {
            throw std::invalid_argument("Unknown form field");
        }
        return *field;
    }
}