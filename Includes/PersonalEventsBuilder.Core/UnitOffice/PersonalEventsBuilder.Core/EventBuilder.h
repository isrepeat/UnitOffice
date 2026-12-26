#pragma once
#include "Presentation/Workspace/Workspace.h"
#include "Definitions/EventModes.h"
#include "Modes/EventModeCatalog.h"
#include "Udk/Operations/Operation.h"

#include <optional>
#include <memory>
#include <string>
#include <array>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        using PersonnelTable_t = std::shared_ptr<const excel::core::Table<std::wstring>>;

        EventBuilder();

        //
        // Api
        //
        const EventModeCatalog& Catalog() const noexcept;
        const EventModeDefinition& SelectedMode() const;
        presentation::workspace::Workspace& GetWorkspace() &;
        const presentation::workspace::Workspace& GetWorkspace() const &;
        const presentation::workspace::Workspace& GetWorkspace() const && = delete;
        udk::operations::Operation<PersonnelTable_t> BeginSourceLoad(udk::operations::OperationManager& operationManager);
        udk::operations::Operation<PersonnelTable_t> BeginSearch(udk::operations::OperationManager& operationManager, enums::RegionId searchField, std::wstring text);
        void SelectMode(const EventModeId& eventModeId);

    private:
        static constexpr std::array persistentGroups{
            enums::GroupId::Form,
            enums::GroupId::FormEventPlace,
            enums::GroupId::FormArrivalDate,
            enums::GroupId::FormDepartureDate,
            enums::GroupId::FormDepartureTerm,
            enums::GroupId::FormStatusChangeDate
        };

        void SaveFormValues();
        void RestoreFormValues(presentation::workspace::Workspace& workspace) const;
        static bool st_ShouldPreserveValue(enums::GroupId groupId);

        PersonnelTable_t personnel;
        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::map<enums::RegionId, std::wstring> mapRegionIdToValue;
        std::optional<presentation::workspace::Workspace> workspace;
    };
}