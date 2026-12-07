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

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, enums::CandidateRegionId> EventBuilder::GetCandidateLayout() const {
        using FieldId_t = enums::FormFieldId;
        // Образцы данных для текущего прототипа рабочего пространства.
        const presentation::tables::CandidateRecord candidates[] = {
            {
                .values = {
                    { FieldId_t::Name, L"Дмитро Бондар" },
                    { FieldId_t::Rank, L"солдат" },
                },
                .extensions = {
                    {
                        .group = enums::FormGroupId::Document,
                        .occurrence = 0,
                        .values = {
                            { FieldId_t::DocumentKind, L"Довідка ВЛК" },
                            { FieldId_t::DocumentNumber, L"41" },
                            { FieldId_t::DocumentDate, L"05.12" },
                        },
                    },
                    {
                        .group = enums::FormGroupId::Document,
                        .occurrence = 1,
                        .values = {
                            { FieldId_t::DocumentKind, L"Медична карта" },
                            { FieldId_t::DocumentNumber, L"18" },
                            { FieldId_t::DocumentDate, L"06.12" },
                        },
                    },
                },
            },
            {
                .values = {
                    { FieldId_t::Name, L"Андрій Мельник" },
                    { FieldId_t::Rank, L"солдат" },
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