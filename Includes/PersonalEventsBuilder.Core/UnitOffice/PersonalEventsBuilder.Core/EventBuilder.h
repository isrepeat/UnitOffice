#pragma once
#include "Presentation/Workspace/Workspace.h"
#include "Definitions/EventModes.h"
#include "Modes/EventModeCatalog.h"
#include "Udk/Operations/Operation.h"

#include <string_view>
#include <functional>
#include <optional>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core {
    namespace data {
        class Declensions;
    } // namespace data

    class EventWordPreview;

    class EventBuilder {
    public:
        using PersonnelTable_t = std::shared_ptr<const excel::core::Table<std::wstring>>;

        using ResourceProviderFn_t = std::function<std::optional<std::wstring>(std::wstring_view, std::wstring_view)>;

        struct Sources {
            PersonnelTable_t personnel;
            std::shared_ptr<const data::Declensions> declensions;
        };

        explicit EventBuilder(ResourceProviderFn_t resourceProviderFn = {});

        //
        // Api
        //
        const EventModeCatalog& Catalog() const noexcept;
        const EventModeDefinition& SelectedMode() const;
        presentation::workspace::Workspace& GetWorkspace() &;
        const presentation::workspace::Workspace& GetWorkspace() const &;
        const presentation::workspace::Workspace& GetWorkspace() const && = delete;
        udk::operations::Operation<Sources> BeginSourceLoad(udk::operations::OperationManager& operationManager);
        udk::operations::Operation<PersonnelTable_t> BeginSearch(udk::operations::OperationManager& operationManager, enums::RegionId searchField, std::wstring text);
        udk::operations::Operation<std::wstring> BeginPreview(
            udk::operations::OperationManager& operationManager,
            std::wstring directory,
            bool reload,
            std::function<void(std::wstring)> apply
        );
        void SelectMode(const EventModeId& eventModeId);

        [[nodiscard]] data::EventDraft::SubscriptionToken_t SubscribePreviewChanged(const data::EventDraft::ChangedFn_t::HandlerFunc_t& handler);

        static bool st_SupportsSearch(enums::RegionId regionId) noexcept;

    private:
        Sources sources;
        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::shared_ptr<EventWordPreview> eventWordPreview;
        data::EventDraft::SubscriptionToken_t workspaceSubscription;
        std::shared_ptr<data::EventDraft::ChangedFn_t> previewChanged = std::make_shared<data::EventDraft::ChangedFn_t>();
        std::optional<presentation::workspace::Workspace> workspace;
    };
}