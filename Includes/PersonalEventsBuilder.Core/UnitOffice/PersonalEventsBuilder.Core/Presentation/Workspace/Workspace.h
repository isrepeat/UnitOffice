#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Layout/GroupLayout.h"
#include "../../Modes/EventModeDefinition.h"
#include "../../Data/EventDraft.h"

#include "WorkspaceLayoutData.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class Workspace {
    public:
        explicit Workspace(const EventModeDefinition& eventModeDefinition, data::EventData eventData = {});

        //
        // Api
        //
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField);
        data::EventData GetFormValues() const;
        [[nodiscard]] data::EventDraft::SubscriptionToken_t SubscribeChanged(const data::EventDraft::ChangedFn_t::HandlerFunc_t& handlerFn);
        WorkspaceLayoutData GetLayoutData() const &;
        WorkspaceLayoutData GetLayoutData() const && = delete;

    private:
        void BindFields();

    private:
        layout::GroupLayout formLayout;
        layout::GroupLayout candidatesTableLayout;

        enums::RegionId searchField{};
        std::vector<data::Personal> candidates;
        std::shared_ptr<data::EventDraft> eventDraft;
    };
}