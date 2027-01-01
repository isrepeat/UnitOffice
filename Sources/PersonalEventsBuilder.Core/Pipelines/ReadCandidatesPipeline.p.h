#pragma once
#include "../Definitions/Contracts/CandidateSearch.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h"

namespace unitoffice::personaleventsbuilder::core::pipelines {
    namespace contracts = definitions::contracts;
    namespace pipeline = udk::pipeline;

    class ReadCandidatesPipeline : public pipeline::Pipeline<contracts::IPersonnelTable, contracts::ICandidates> {
        using MyBase_t = pipeline::Pipeline<contracts::IPersonnelTable, contracts::ICandidates>;

    public:
        pipeline::Value<MyBase_t::Output_t> Execute(pipeline::Value<MyBase_t::Input_t> table) const;
    };
}