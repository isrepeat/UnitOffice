#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Presentation/Form/FormBuilder.p.h"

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

    const presentation::form::FormLayout_t& EventBuilder::GetFormLayout() const {
        return this->mapEventModeIdToModeLayout.at(this->selectedMode).formLayout;
    }

    void EventBuilder::AddDocument() {
        presentation::form::FormBuilder::st_AppendDocument(this->mapEventModeIdToModeLayout.at(this->selectedMode).formLayout);
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);

        // Создаём раскладку формы при первом выборе режима.
        if (!this->mapEventModeIdToModeLayout.contains(mode.id)) {
            ModeLayout modeLayout;
            modeLayout.formLayout = presentation::form::FormBuilder::st_CreateLayout(mode.formGroups);
            for (const auto group : mode.formGroups) {
                if (group == enums::GroupId::FormExDocument) {
                    presentation::form::FormBuilder::st_AppendDocument(modeLayout.formLayout);
                }
            }
            this->mapEventModeIdToModeLayout.emplace(mode.id, std::move(modeLayout));
        }
        this->selectedMode = mode.id;
    }
}