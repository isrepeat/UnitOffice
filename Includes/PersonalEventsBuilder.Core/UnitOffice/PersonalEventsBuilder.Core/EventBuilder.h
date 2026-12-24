#pragma once
#include "Presentation/Workspace/GroupLayout.h"
#include "EventModeCatalog.h"

#include <optional>
#include <string>
#include <array>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        EventBuilder();

        //
        // Api
        //
        const EventModeCatalog& Catalog() const noexcept;
        const EventModeDefinition& SelectedMode() const;
        presentation::workspace::WorkspaceLayout GetWorkspaceLayout() const;
        void UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data);
        void AddDocument();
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
        void RestoreFormValues(presentation::workspace::GroupLayout& layout) const;
        static bool st_ShouldPreserveValue(enums::GroupId groupId);

        EventModeId selectedMode;
        EventModeCatalog eventModeCatalog;
        std::map<enums::RegionId, std::wstring> mapRegionIdToValue;
        std::optional<presentation::workspace::GroupLayout> formLayout;
        std::optional<presentation::workspace::GroupLayout> candidatesTableLayout;
    };
}