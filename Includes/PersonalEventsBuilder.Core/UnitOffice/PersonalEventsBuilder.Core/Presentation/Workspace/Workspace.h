#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Layout/GroupLayout.h"
#include "../../Modes/EventModeDefinition.h"
#include "../../Data/EventDraft.h"

#include "WorkspaceLayoutData.h"

#include <functional>
#include <cstddef>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class Workspace {
    public:
        explicit Workspace(const EventModeDefinition& eventModeDefinition, data::EventData eventData = {});

        //
        // Api
        //
        using Table_t = std::shared_ptr<const excel::core::Table<std::wstring>>;
        struct SearchRequest {
            excel::core::Column column;
            std::wstring text;
            std::function<void(Table_t)> apply;
        };

        SearchRequest PrepareSearch(enums::RegionId searchField, std::wstring text = {});
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void UpdateCandidates(Table_t personnelTable, enums::RegionId searchField);
        data::EventData GetFormValues() const;
        [[nodiscard]] data::EventDraft::SubscriptionToken_t SubscribeChanged(const data::EventDraft::ChangedFn_t::HandlerFunc_t& handlerFn);
        WorkspaceLayoutData GetLayoutData() const &;
        WorkspaceLayoutData GetLayoutData() const && = delete;

    private:
        void BindFields();

    private:
        layout::GroupLayout formLayout;
        struct CandidateState;
        std::shared_ptr<CandidateState> candidateState;
        std::shared_ptr<data::EventDraft> eventDraft;
    };
}