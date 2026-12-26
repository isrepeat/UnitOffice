#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Preview/EventWordPreview.p.h"
#include "Enums/OperationType.p.h"
#include "Data/PersonnelSource.p.h"
#include "Data/Declensions.p.h"

#include <algorithm>
#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder(ResourceProviderFn_t resourceProviderFn)
        : eventWordPreview{ std::make_shared<EventWordPreview>(std::move(resourceProviderFn)) } {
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

    udk::operations::Operation<EventBuilder::Sources> EventBuilder::BeginSourceLoad(udk::operations::OperationManager& operationManager) {
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::LoadSources), .cancellable = true }),
            [](std::stop_token stopToken) {
                const auto config = configuration::Configuration::LoadDefault();
                auto personnel = data::PersonnelSource::st_Load(config, stopToken);
                if (!personnel || stopToken.stop_requested()) {
                    return Sources{};
                }
                return Sources{ personnel, std::make_shared<data::Declensions>(config, *personnel, stopToken) };
            },
            [this](Sources sources) {
                this->sources = std::move(sources);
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
        if (!this->sources.personnel) {
            throw std::logic_error("Personnel source is not loaded");
        }
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::SearchCandidates), .cancellable = true }),
            [table = this->sources.personnel, text = std::move(text)](std::stop_token stopToken) {
                return data::PersonnelSource::st_Find(*table, text, stopToken);
            },
            [this, searchField](PersonnelTable_t table) {
                this->GetWorkspace().UpdateCandidates(std::move(table), searchField);
            },
        };
    }

    udk::operations::Operation<std::wstring> EventBuilder::BeginPreview(
        udk::operations::OperationManager& operationManager,
        std::wstring directory,
        bool reload,
        std::function<void(std::wstring)> apply
    ) {
        const auto& templateId = this->SelectedMode().previewTemplateId;
        if (templateId.empty()) {
            throw std::logic_error("No preview template for this mode");
        }
        auto context = preview::RenderContext::st_FromTreatment(
            this->GetWorkspace().GetLayoutData().formLayout,
            this->sources.declensions.get()
        );
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::RenderPreview), .cancellable = true }),
            [renderer = this->eventWordPreview, directory = std::move(directory), templateId, context = std::move(context), reload](std::stop_token stopToken) {
                return renderer->Render(directory, templateId, context, reload, stopToken);
            },
            std::move(apply),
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