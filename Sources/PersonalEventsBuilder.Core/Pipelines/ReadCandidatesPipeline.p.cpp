#include "ReadCandidatesPipeline.p.h"

#include "../Definitions/Composition.p.h"

#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::pipelines {
    pipeline::Value<ReadCandidatesPipeline::MyBase_t::Output_t> ReadCandidatesPipeline::Execute(pipeline::Value<MyBase_t::Input_t> table) const {
        if (!table.data) {
            throw std::invalid_argument("Missing candidates");
        }

        const auto& nodePersonnel = definitions::Composition::nodePersonnel;
        const auto& nodeCandidates = definitions::Composition::nodeCandidates;
        auto candidates = MyBase_t::Output_t::Value_t(table.data->RowCount());
        for (std::size_t index = 0; index < candidates.size(); ++index) {
            const auto row = table.data->RowAt(index);
            pipeline::Node<void, contracts::IPersonalSource>(row >> nodePersonnel.outRow)
                .Node<contracts::IPersonalSource, contracts::IPersonal>(nodePersonnel.opReadPersonal)
                .Node<contracts::IPersonal, void>(nodeCandidates.inCandidate >> candidates[index]);
        }
        return { std::move(candidates) };
    }
}