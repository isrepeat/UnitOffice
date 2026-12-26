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
#include <array>
#include <map>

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

    private:
        static constexpr std::array persistentGroups{
            enums::GroupId::Form,
            enums::GroupId::FormHospital,
            enums::GroupId::FormEventPlace,
            enums::GroupId::FormArrivalDate,
            enums::GroupId::FormDepartureDate,
            enums::GroupId::FormDepartureTerm,
            enums::GroupId::FormStatusChangeDate
        };

        void SaveFormValues();
        void RestoreFormValues(presentation::workspace::Workspace& workspace) const;
        static bool st_ShouldPreserveValue(enums::GroupId groupId);

    private:
        Sources sources;
        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::shared_ptr<EventWordPreview> eventWordPreview;
        std::map<enums::RegionId, std::wstring> mapRegionIdToValue;
        std::optional<presentation::workspace::Workspace> workspace;
    };
}