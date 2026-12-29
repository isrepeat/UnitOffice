#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Layout/GroupLayout.h"
#include "../../Modes/EventModeDefinition.h"
#include "../../Data/Values.h"

#include "WorkspaceLayoutData.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class Workspace {
    public:
        explicit Workspace(const EventModeDefinition& eventModeDefinition, data::EventValues eventValues = {});

        //
        // Api
        //
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField);
        data::EventValues GetFormValues() const;
        [[nodiscard]] data::ValueStore::SubscriptionToken_t SubscribeChanged(const data::ValueStore::ChangedFn_t::HandlerFunc_t& handlerFn);
        WorkspaceLayoutData GetLayoutData() const &;
        WorkspaceLayoutData GetLayoutData() const && = delete;

    private:
        void BindFields();
        std::shared_ptr<data::ValueStore> CreateStore(data::Values_t mapValueIdToValue);

    private:
        layout::GroupLayout formLayout;
        layout::GroupLayout candidatesTableLayout;

        std::vector<data::Values_t> candidates;
        std::shared_ptr<data::ValueStore> main;
        std::shared_ptr<data::ValueStore> primaryDocument;
        std::shared_ptr<data::ValueStore::ChangedFn_t> changed = std::make_shared<data::ValueStore::ChangedFn_t>();
        std::vector<std::shared_ptr<data::ValueStore>> documents;
        std::vector<data::ValueStore::SubscriptionToken_t> subscriptions;
    };
}