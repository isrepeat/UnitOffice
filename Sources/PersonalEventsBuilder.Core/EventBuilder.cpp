#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

#define UNITOFFICE_SHOW_SAMPLE_CANDIDATE_EXTENSIONS 0

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder()
        : formLayout{ presentation::workspace::WorkspacePresentation::st_CreateFormLayout(this->SelectedMode().formGroups) } {
    }

    //
    // Api
    //
    const presentation::forms::FormLayout_t& EventBuilder::GetFormLayout() const {
        return this->formLayout;
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> EventBuilder::GetCandidateLayout() const {
        // Образцы данных для текущего прототипа рабочего пространства.
        const CandidateRecord candidates[] = {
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
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(this->formLayout, candidates);
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        auto layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
        this->selectedMode = mode.id;
        this->formLayout = std::move(layout);
    }
}