#pragma once
#include "ReadCandidatesPipeline.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/GroupLayout.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventDraft.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Async/CoEvent.h"

namespace unitoffice::personaleventsbuilder::core::pipelines {
    class SearchCandidatesPipeline : public pipeline::Pipeline<contracts::ISearchRequest, void> {
        using MyBase_t = pipeline::Pipeline<contracts::ISearchRequest, void>;

    public:
        struct Query {
            excel::core::Column column;
            std::wstring text;
        };

        SearchCandidatesPipeline(presentation::layout::GroupLayout& groupLayout, data::EventDraft& eventDraft);

        udk::async::CoTask<void> Execute(pipeline::Value<MyBase_t::Input_t> searchRequest);
        Query TakeQuery();
        void SetResults(contracts::IPersonnelTable::Value_t table);
        void Select(std::size_t index);

    private:
        udk::async::CoTask<contracts::IPersonnelTable::Value_t> Find(const MyBase_t::Input_t::Value_t& searchRequest);
        void Show(const contracts::ICandidates::Value_t& candidates, bool isPerson);

        presentation::layout::GroupLayout& groupLayout;
        data::EventDraft& eventDraft;
        ReadCandidatesPipeline readCandidatesPipeline;
        Query query{};
        udk::async::CoEvent<contracts::IPersonnelTable::Value_t> resultsCoEvent;
        udk::async::CoEvent<std::size_t> selectionCoEvent;
        std::size_t candidateCount{};
    };
}