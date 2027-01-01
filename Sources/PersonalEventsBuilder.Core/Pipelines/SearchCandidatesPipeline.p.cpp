#include "SearchCandidatesPipeline.p.h"

#include "../Presentation/Workspace/Composition/CandidatesTableComposition.p.h"
#include "../Definitions/Composition.p.h"

#include <functional>
#include <stdexcept>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::pipelines {
    using Composition_t = definitions::Composition;

    SearchCandidatesPipeline::SearchCandidatesPipeline(presentation::layout::GroupLayout& groupLayout, data::EventDraft& eventDraft)
        : groupLayout{ groupLayout }
        , eventDraft{ eventDraft } {
    }

    udk::async::CoTask<void> SearchCandidatesPipeline::Execute(pipeline::Value<MyBase_t::Input_t> searchRequest) {
        const auto& nodeCandidates = Composition_t::nodeCandidates;
        const auto& nodeDraft = Composition_t::nodeDraft;
        const bool isPerson = Composition_t::SearchFields::person.Contains(searchRequest.data.field);

        // Publish only after every row has been converted.
        auto table = co_await searchRequest.Node<MyBase_t::Input_t, contracts::IPersonnelTable>(
            std::bind_front(&SearchCandidatesPipeline::Find, this)
        );
        const auto candidates = table.Node<contracts::IPersonnelTable, contracts::ICandidates>(this->readCandidatesPipeline);
        table.data.reset();
        this->Show(candidates.data, isPerson);

        // Each selection edits the current draft in a single transaction.
        while (!candidates.data.empty()) {
            const auto index = co_await this->selectionCoEvent;
            const auto selectedCandidate = pipeline::Node<void, contracts::IPersonal>(candidates.data.at(index) >> nodeCandidates.outCandidate);
            this->eventDraft.Edit([&](data::EventData& eventData) {
                if (isPerson) {
                    selectedCandidate.Node<contracts::IPersonal, void>(nodeDraft.inPerson >> eventData);
                } else {
                    selectedCandidate.Node<contracts::IPersonal, void>(nodeDraft.inReportAuthor >> eventData);
                }
            });
        }
    }

    udk::async::CoTask<contracts::IPersonnelTable::Value_t> SearchCandidatesPipeline::Find(const MyBase_t::Input_t::Value_t& searchRequest) {
        const auto* column = Composition_t::fields.FindColumn(searchRequest.field);
        if (!column) {
            throw std::invalid_argument("Unknown candidate search field");
        }
        this->query = { *column, searchRequest.text };
        co_return co_await this->resultsCoEvent;
    }

    SearchCandidatesPipeline::Query SearchCandidatesPipeline::TakeQuery() {
        return std::move(this->query);
    }

    void SearchCandidatesPipeline::SetResults(contracts::IPersonnelTable::Value_t table) {
        this->resultsCoEvent.Send(std::move(table));
    }

    void SearchCandidatesPipeline::Show(const contracts::ICandidates::Value_t& candidates, bool isPerson) {
        using Candidates_t = Composition_t::Candidates_t;
        constexpr presentation::layout::RegionKey regionKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable };
        const auto columns = isPerson
            ? std::span<const std::wstring_view>{ Candidates_t::personColumns }
            : std::span<const std::wstring_view>{ Candidates_t::reportColumns };
        auto& tableContent = this->groupLayout.GetContent<presentation::content::TableContent>(regionKey);
        presentation::workspace::composition::CandidatesTableComposition::candidates.SetRows(
            tableContent,
            Composition_t::nodeCandidates.outCandidate.Root(),
            candidates,
            columns
        );
        this->groupLayout.Arrange();
        this->candidateCount = candidates.size();
    }

    void SearchCandidatesPipeline::Select(std::size_t index) {
        if (index >= this->candidateCount) {
            throw std::out_of_range("Candidate index");
        }
        this->selectionCoEvent.Send(index);
    }
}