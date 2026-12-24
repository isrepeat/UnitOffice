#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Presentation/Workspace/Builders/WorkspaceBuilder.p.h"

#include <algorithm>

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

    presentation::workspace::WorkspaceLayout EventBuilder::GetWorkspaceLayout() const {
        return {
            this->formLayout->GetLayoutData(),
            this->candidatesTableLayout->GetLayoutData(),
        };
    }

    void EventBuilder::UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data) {
        auto& layout = *this->candidatesTableLayout;
        auto& table = layout.GetContent<presentation::workspace::TableContent>({ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable });
        table.SetData(std::move(data));
        layout.Arrange();
    }

    void EventBuilder::AddDocument() {
        auto& layout = *this->formLayout;
        const auto key = layout.AppendGroup(enums::GroupId::FormExDocument);
        try {
            layout.Arrange();
        } catch (...) {
            layout.RemoveGroup(key);
            throw;
        }
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        // Сохраняем только поля текущей формы. Значения отсутствующих полей остаются в словаре.
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        this->SaveFormValues();

        // Подготавливаем обе раскладки до замены текущих.
        auto form = presentation::workspace::WorkspaceBuilder::st_CreateFormLayout(mode);
        auto candidates = presentation::workspace::WorkspaceBuilder::st_CreateCandidatesTableLayout(mode);
        this->RestoreFormValues(form);

        this->formLayout = std::move(form);
        this->candidatesTableLayout = std::move(candidates);
        this->selectedMode = mode.id;
    }

        void EventBuilder::SaveFormValues() {
        if (!this->formLayout) {
            return;
        }
        for (const auto& entry : this->formLayout->GetLayoutData().entries) {
            if (!entry.key || !st_ShouldPreserveValue(entry.key->groupKey.groupId)) {
                continue;
            }
            if (const auto* field = std::get_if<std::shared_ptr<presentation::workspace::FieldContent>>(&entry.region.content)) {
                this->mapRegionIdToValue.insert_or_assign(entry.key->regionId, (*field)->GetValue());
            }
        }
    }

    void EventBuilder::RestoreFormValues(presentation::workspace::GroupLayout& layout) const {
        for (const auto& entry : layout.GetLayoutData().entries) {
            if (!entry.key || !st_ShouldPreserveValue(entry.key->groupKey.groupId)) {
                continue;
            }
            const auto value = this->mapRegionIdToValue.find(entry.key->regionId);
            if (value == this->mapRegionIdToValue.end()) {
                continue;
            }
            if (const auto* field = std::get_if<std::shared_ptr<presentation::workspace::FieldContent>>(&entry.region.content)) {
                (*field)->SetValue(value->second);
            }
        }
    }

    bool EventBuilder::st_ShouldPreserveValue(enums::GroupId groupId) {
        return std::ranges::find(persistentGroups, groupId) != persistentGroups.end();
    }
}