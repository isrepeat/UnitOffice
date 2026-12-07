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
    const presentation::forms::FormLayout& EventBuilder::GetFormLayout() const {
        return this->formLayout;
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>> EventBuilder::GetCandidateLayout() const {
        using FieldId = enums::FormFieldId;
        // Образцы данных для текущего прототипа рабочего пространства.
        const presentation::tables::CandidateRecord candidates[] = {
            {
                .values = {
                    { FieldId::Name, L"Дмитро Бондар" },
                    { FieldId::Rank, L"солдат" },
                },
                .extensions = {
                    {
                        .group = enums::FormGroupId::Document,
                        .occurrence = 0,
                        .values = {
                            { FieldId::DocumentKind, L"Довідка ВЛК" },
                            { FieldId::DocumentNumber, L"41" },
                            { FieldId::DocumentDate, L"05.12" },
                        },
                    },
                    {
                        .group = enums::FormGroupId::Document,
                        .occurrence = 1,
                        .values = {
                            { FieldId::DocumentKind, L"Медична карта" },
                            { FieldId::DocumentNumber, L"18" },
                            { FieldId::DocumentDate, L"06.12" },
                        },
                    },
                },
            },
            {
                .values = {
                    { FieldId::Name, L"Андрій Мельник" },
                    { FieldId::Rank, L"солдат" },
                },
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