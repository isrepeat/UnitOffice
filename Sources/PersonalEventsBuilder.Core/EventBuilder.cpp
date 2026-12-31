#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "Definitions/Composition.p.h"
#include "Preview/EventWordPreview.p.h"
#include "Events/FromTreatmentBuilder.p.h"
#include "Enums/OperationType.p.h"
#include "Data/PersonnelSource.p.h"
#include "Data/Declensions.p.h"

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
                this->previewChanged->Invoke();
            },
        };
    }

    udk::operations::Operation<EventBuilder::PersonnelTable_t> EventBuilder::BeginSearch(
        udk::operations::OperationManager& operationManager,
        enums::RegionId searchField,
        std::wstring text
    ) {
        const auto* column = definitions::Composition::Pipeline_t::fields.FindColumn(searchField);
        if (!column) {
            throw std::invalid_argument("Unknown candidate search field");
        }
        if (!this->sources.personnel) {
            throw std::logic_error("Personnel source is not loaded");
        }
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::SearchCandidates), .cancellable = true }),
            [table = this->sources.personnel, column = *column, text = std::move(text)](std::stop_token stopToken) {
                return data::PersonnelSource::st_Find(*table, column, text, stopToken);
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
        const auto event = events::FromTreatmentBuilder::Read(
            this->GetWorkspace().GetFormValues(),
            this->sources.declensions.get()
        );
        auto context = events::FromTreatmentBuilder::CreateRenderContext(event);
        return {
            operationManager.BeginOperation({ .operationTypeId = static_cast<int>(enums::OperationType::RenderPreview), .cancellable = true }),
            [renderer = this->eventWordPreview, directory = std::move(directory), templateId, context = std::move(context), reload](std::stop_token stopToken) {
                return renderer->Render(directory, templateId, context, reload, stopToken);
            },
            std::move(apply),
        };
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);

        // Сохраняем общие данные, дополнительные документы создаёт новый режим.
        auto values = this->workspace ? this->workspace->GetFormValues() : data::EventData{};
        values.documents.clear();
        presentation::workspace::Workspace nextWorkspace{ mode, std::move(values) };
        auto subscription = nextWorkspace.SubscribeChanged([changed = this->previewChanged] {
            changed->Invoke();
        });

        this->workspace = std::move(nextWorkspace);
        this->workspaceSubscription = std::move(subscription);
        this->selectedMode = mode.id;
        this->previewChanged->Invoke();
    }

    data::EventDraft::SubscriptionToken_t EventBuilder::SubscribePreviewChanged(const data::EventDraft::ChangedFn_t::HandlerFunc_t& handler) {
        return this->previewChanged->Subscribe(handler);
    }

    bool EventBuilder::st_SupportsSearch(enums::RegionId regionId) noexcept {
        return definitions::Composition::Pipeline_t::fields.Contains(regionId);
    }
}