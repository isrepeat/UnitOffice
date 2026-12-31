#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/Workspace.h"

#include "../../Definitions/Composition.p.h"
#include "../../Search/CandidateRows.p.h"

#include "Composition/CandidatesTableComposition.p.h"
#include "Composition/FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    using Pipeline_t = definitions::Composition::Pipeline_t;

    namespace details {
        constexpr layout::RegionKey candidatesKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable };
    } // namespace details

    Workspace::Workspace(const EventModeDefinition& eventModeDefinition, data::EventData eventData)
        : formLayout{ layout::GroupLayout::st_Create(composition::FormComposition::composition, eventModeDefinition.formGroups) }
        , candidatesTableLayout{ layout::GroupLayout::st_Create(
            composition::CandidatesTableComposition::composition,
            eventModeDefinition.candidatesTableGroups,
            this->formLayout.GetLayoutData()
        ) } {
        // Некоторые режимы сразу создают дополнительные строки документов.
        eventData.documents.resize(static_cast<std::size_t>(std::ranges::count(eventModeDefinition.formGroups, enums::GroupId::FormExDocument)));
        this->eventDraft = std::make_shared<data::EventDraft>(std::move(eventData));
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

    void Workspace::UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField) {
        if (!data) {
            throw std::invalid_argument("Missing candidates");
        }

        // Проекция и применение используют один результат переноса.
        auto rows = search::CandidateRows<Pipeline_t>::Read(*data);
        auto& table = this->candidatesTableLayout.GetContent<content::TableContent>(details::candidatesKey);
        Pipeline_t::Visit(searchField, [&](auto route) {
            composition::CandidatesTableComposition::candidates.SetRows(
                table,
                Pipeline_t::candidate,
                rows,
                route.columns
            );
        });
        this->searchField = searchField;
        this->candidates = std::move(rows);
        this->candidatesTableLayout.Arrange();
    }

    void Workspace::ApplyCandidate(std::size_t index) {
        const auto& candidate = this->candidates.at(index);
        Pipeline_t::Visit(this->searchField, [&](auto route) {
            using Apply_t = typename decltype(route)::Apply_t;
            this->eventDraft->Edit([&](data::EventData& eventData) {
                Apply_t::Execute(candidate, eventData);
            });
        });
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
            this->candidatesTableLayout.GetLayoutData(),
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