#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() {
        this->SelectMode(modes::statuschange::st_TreatmentToMedicalLeave);
    }

    //
    // Api
    //
    const EventModeCatalog& EventBuilder::Catalog() const noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    const presentation::forms::FormLayout_t& EventBuilder::GetFormLayout() const {
        return this->layouts.at(this->selectedMode.value);
    }

    void EventBuilder::AddDocument() {
        presentation::workspace::WorkspacePresentation::st_AppendDocument(this->layouts.at(this->selectedMode.value));
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);

        // Сохраняем ввод и дополнительные документы отдельно для каждого режима.
        if (!this->layouts.contains(mode.id.value)) {
            auto layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
            for (const auto group : mode.formGroups) {
                if (group == enums::GroupId::FormExDocument) {
                    presentation::workspace::WorkspacePresentation::st_AppendDocument(layout);
                }
            }
            this->layouts.emplace(mode.id.value, std::move(layout));
        }
        this->selectedMode = mode.id;
    }
}