#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#if defined(PEB_CANDIDATE_SAMPLE)
#include "Data/CandidateSample.p.h"
#endif

#include <algorithm>
#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder() {
        this->SelectMode(Modes::StatusChange::st_TreatmentToMedicalLeave);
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

    presentation::workspace::Workspace& EventBuilder::GetWorkspace() & {
        return this->workspace.value();
    }

    const presentation::workspace::Workspace& EventBuilder::GetWorkspace() const & {
        return this->workspace.value();
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        // Сохраняем только поля текущей формы. Значения отсутствующих полей остаются в словаре.
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        this->SaveFormValues();

        // Подготавливаем обе раскладки до замены текущих.
        presentation::workspace::Workspace nextWorkspace{ mode };
        this->RestoreFormValues(nextWorkspace);

#if defined(PEB_CANDIDATE_SAMPLE)
        nextWorkspace.UpdateCandidates(data::CandidateSample::st_GetData());
#endif

        this->workspace = std::move(nextWorkspace);
        this->selectedMode = mode.id;
    }

    void EventBuilder::SaveFormValues() {
        if (!this->workspace) {
            return;
        }
        for (const auto& entry : this->workspace->GetLayoutData().formLayout.entries) {
            if (!entry.key || !st_ShouldPreserveValue(entry.key->groupKey.groupId)) {
                continue;
            }
            if (const auto* field = std::get_if<std::shared_ptr<presentation::content::FieldContent>>(&entry.region.content)) {
                this->mapRegionIdToValue.insert_or_assign(entry.key->regionId, (*field)->GetValue());
            }
        }
    }

    void EventBuilder::RestoreFormValues(presentation::workspace::Workspace& workspace) const {
        for (const auto& entry : workspace.GetLayoutData().formLayout.entries) {
            if (!entry.key || !st_ShouldPreserveValue(entry.key->groupKey.groupId)) {
                continue;
            }
            const auto value = this->mapRegionIdToValue.find(entry.key->regionId);
            if (value == this->mapRegionIdToValue.end()) {
                continue;
            }
            if (const auto* field = std::get_if<std::shared_ptr<presentation::content::FieldContent>>(&entry.region.content)) {
                (*field)->SetValue(value->second);
            }
        }
    }

    bool EventBuilder::st_ShouldPreserveValue(enums::GroupId groupId) {
        return std::ranges::find(persistentGroups, groupId) != persistentGroups.end();
    }
}