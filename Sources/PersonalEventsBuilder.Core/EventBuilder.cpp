#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Enums/OperationType.p.h"
#include "Data/PersonnelSource.p.h"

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

    udk::operations::Operation<EventBuilder::PersonnelTable_t> EventBuilder::BeginSourceLoad(udk::operations::OperationManager& operationManager) {
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::LoadSources), .cancellable = true }),
            data::PersonnelSource::st_Load,
            [this](PersonnelTable_t table) {
                this->personnel = std::move(table);
            },
        };
    }

    udk::operations::Operation<EventBuilder::PersonnelTable_t> EventBuilder::BeginSearch(
        udk::operations::OperationManager& operationManager,
        enums::RegionId searchField,
        std::wstring text
    ) {
        if (searchField != enums::RegionId::FieldName && searchField != enums::RegionId::FieldReportName) {
            throw std::invalid_argument("Unknown candidate search field");
        }
        if (!this->personnel) {
            throw std::logic_error("Personnel source is not loaded");
        }
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::SearchCandidates), .cancellable = true }),
            [table = this->personnel, text = std::move(text)](std::stop_token stopToken) {
                return data::PersonnelSource::st_Find(*table, text, stopToken);
            },
            [this, searchField](PersonnelTable_t table) {
                this->GetWorkspace().UpdateCandidates(std::move(table), searchField);
            },
        };
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        // Сохраняем только поля текущей формы. Значения отсутствующих полей остаются в словаре.
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        this->SaveFormValues();

        // Подготавливаем обе раскладки до замены текущих.
        presentation::workspace::Workspace nextWorkspace{ mode };
        this->RestoreFormValues(nextWorkspace);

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
            if (const auto* field = entry.region.content.FindShared<presentation::content::FieldContent>()) {
                this->mapRegionIdToValue.insert_or_assign(entry.key->regionId, field->GetValue());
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
            if (auto* field = entry.region.content.FindShared<presentation::content::FieldContent>()) {
                field->SetValue(value->second);
            }
        }
    }

    bool EventBuilder::st_ShouldPreserveValue(enums::GroupId groupId) {
        return std::ranges::find(persistentGroups, groupId) != persistentGroups.end();
    }
}