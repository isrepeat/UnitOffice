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
        const presentation::tables::CandidateRecord candidates[] = {
            {
                .values = {
                    { enums::RegionId::FieldName, L"Дмитро Бондар" },
                    { enums::RegionId::FieldRank, L"солдат" },
                },
                .extensions = {
                    {
                        .group = enums::GroupId::FormDocument,
                        .values = {
                            { enums::RegionId::FieldDocumentKind, L"Довідка ВЛК" },
                            { enums::RegionId::FieldDocumentNumber, L"41" },
                            { enums::RegionId::FieldDocumentDate, L"05.12" },
                        },
                    },
                    {
                        .group = enums::GroupId::FormDocument,
                        .values = {
                            { enums::RegionId::FieldDocumentKind, L"Медична карта" },
                            { enums::RegionId::FieldDocumentNumber, L"18" },
                            { enums::RegionId::FieldDocumentDate, L"06.12" },
                        },
                    },
                },
            },
            {
                .values = {
                    { enums::RegionId::FieldName, L"Андрій Мельник" },
                    { enums::RegionId::FieldRank, L"солдат" },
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