#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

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
                .extensions = {
                    CandidateDocument{ .kind = L"Довідка ВЛК", .number = L"41", .date = L"05.12" },
                    CandidateDocument{ .kind = L"Медична карта", .number = L"18", .date = L"06.12" },
                },
            },
            {
                .name = L"Андрій Мельник",
                .rank = L"солдат",
            },
        };
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(
            this->formLayout,
            this->SelectedMode().formGroups,
            candidates
        );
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