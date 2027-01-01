#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/Workspace.h"

#include "../../Pipelines/SearchCandidatesPipeline.p.h"

#include "Composition/CandidatesTableComposition.p.h"
#include "Composition/FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        struct SearchSession {
            pipelines::SearchCandidatesPipeline searchCandidatesPipeline;
            udk::async::CoTask<void> coTask;

            SearchSession(
                layout::GroupLayout& groupLayout,
                data::EventDraft& eventDraft,
                definitions::contracts::ISearchRequest::Value_t searchRequest
            )
                : searchCandidatesPipeline{ groupLayout, eventDraft }
                , coTask{ udk::pipeline::Value<definitions::contracts::ISearchRequest>{ std::move(searchRequest) }
                    .Node<definitions::contracts::ISearchRequest, void>(this->searchCandidatesPipeline) } {
            }

            void Check() {
                if (this->coTask.Done()) {
                    this->coTask.Result();
                }
            }
        };
    } // namespace details

    struct Workspace::CandidateState {
        layout::GroupLayout groupLayout;
        std::shared_ptr<data::EventDraft> eventDraft;
        std::shared_ptr<details::SearchSession> pendingSearchSession;
        std::shared_ptr<details::SearchSession> displayedSearchSession;
    };

    Workspace::Workspace(const EventModeDefinition& eventModeDefinition, data::EventData eventData)
        : formLayout{ layout::GroupLayout::st_Create(composition::FormComposition::composition, eventModeDefinition.formGroups) }
        , candidateState{ std::make_shared<CandidateState>(layout::GroupLayout::st_Create(
            composition::CandidatesTableComposition::composition,
            eventModeDefinition.candidatesTableGroups,
            this->formLayout.GetLayoutData()
        )) } {
        // Некоторые режимы сразу создают дополнительные строки документов.
        eventData.documents.resize(static_cast<std::size_t>(std::ranges::count(eventModeDefinition.formGroups, enums::GroupId::FormExDocument)));
        this->eventDraft = std::make_shared<data::EventDraft>(std::move(eventData));
        this->candidateState->eventDraft = this->eventDraft;
        this->BindFields();
    }

    //
    // Api
    //
    void Workspace::AddDocument() {
        const auto key = this->formLayout.AppendGroup(enums::GroupId::FormExDocument);
        try {
            this->formLayout.Arrange();
            this->BindFields();
        } catch (...) {
            this->formLayout.RemoveGroup(key);
            throw;
        }
        this->eventDraft->Edit([](data::EventData& eventData) {
            eventData.documents.emplace_back();
        });
    }

    Workspace::SearchRequest Workspace::PrepareSearch(enums::RegionId searchField, std::wstring text) {
        auto searchSession = std::make_shared<details::SearchSession>(
            this->candidateState->groupLayout,
            *this->eventDraft,
            definitions::contracts::ISearchRequest::Value_t{ searchField, std::move(text) }
        );
        searchSession->coTask.Start();
        searchSession->Check();
        auto query = searchSession->searchCandidatesPipeline.TakeQuery();
        this->candidateState->pendingSearchSession = searchSession;
        return {
            query.column,
            std::move(query.text),
            [weakCandidateState = std::weak_ptr{ this->candidateState }, weakSearchSession = std::weak_ptr{ searchSession }](Table_t personnelTable) {
                const auto activeCandidateState = weakCandidateState.lock();
                const auto currentSearchSession = weakSearchSession.lock();
                if (!activeCandidateState || !currentSearchSession || activeCandidateState->pendingSearchSession != currentSearchSession) {
                    return;
                }
                activeCandidateState->pendingSearchSession.reset();
                currentSearchSession->searchCandidatesPipeline.SetResults(std::move(personnelTable));
                currentSearchSession->Check();
                activeCandidateState->displayedSearchSession = currentSearchSession;
            }
        };
    }

    void Workspace::UpdateCandidates(Table_t personnelTable, enums::RegionId searchField) {
        this->PrepareSearch(searchField).apply(std::move(personnelTable));
    }

    void Workspace::ApplyCandidate(std::size_t index) {
        const auto activeCandidateState = this->candidateState;
        const auto searchSession = activeCandidateState->displayedSearchSession;
        if (!searchSession) {
            throw std::out_of_range("Candidate index");
        }
        searchSession->searchCandidatesPipeline.Select(index);
        searchSession->Check();
    }

    data::EventData Workspace::GetFormValues() const {
        return this->eventDraft->GetData();
    }

    data::EventDraft::SubscriptionToken_t Workspace::SubscribeChanged(const data::EventDraft::ChangedFn_t::HandlerFunc_t& handlerFn) {
        return this->eventDraft->Subscribe(handlerFn);
    }

    WorkspaceLayoutData Workspace::GetLayoutData() const & {
        return {
            this->formLayout.GetLayoutData(),
            this->candidateState->groupLayout.GetLayoutData(),
        };
    }

    //
    // Internal
    //
    void Workspace::BindFields() {
        // Порядок экземпляров задаёт композиция. Вектор документов может менять адрес при добавлении.
        std::vector<layout::GroupKey> groups;
        for (const auto& entry : this->formLayout.GetLayoutData().entries) {
            auto* field = entry.region.content.FindShared<content::FieldContent>();
            if (!entry.key || !field) {
                continue;
            }
            const auto key = entry.key->groupKey;
            if (key.groupId == enums::GroupId::FormExDocument) {
                auto group = std::ranges::find(groups, key);
                if (group == groups.end()) {
                    groups.push_back(key);
                    group = groups.end() - 1;
                }
                const auto index = static_cast<std::size_t>(group - groups.begin());
                field->Bind(this->eventDraft, index);
                continue;
            }
            field->Bind(this->eventDraft);
        }
    }
}