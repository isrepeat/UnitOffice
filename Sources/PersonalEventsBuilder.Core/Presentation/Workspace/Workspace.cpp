#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/Workspace.h"

#include "../../Search/CandidateRows.p.h"

#include "Composition/CandidatesTableComposition.p.h"
#include "Composition/FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        constexpr layout::RegionKey candidatesKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable };
    } // namespace details

    Workspace::Workspace(const EventModeDefinition& eventModeDefinition, data::EventValues eventValues)
        : formLayout{ layout::GroupLayout::st_Create(composition::FormComposition::composition, eventModeDefinition.formGroups) }
        , candidatesTableLayout{ layout::GroupLayout::st_Create(
            composition::CandidatesTableComposition::composition,
            eventModeDefinition.candidatesTableGroups,
            this->formLayout.GetLayoutData()
        ) } {
        this->main = this->CreateStore(std::move(eventValues.mapValueIdToValue));
        this->primaryDocument = this->CreateStore(std::move(eventValues.mapValueIdToDocumentValue));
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
        this->changed->Invoke();
    }

    void Workspace::UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField) {
        if (!data) {
            throw std::invalid_argument("Missing candidates");
        }

        // Проекция и применение используют один результат переноса.
        auto rows = search::CandidateRows::Read(*data, searchField);
        auto& table = this->candidatesTableLayout.GetContent<content::TableContent>(details::candidatesKey);
        table.SetRows(rows, enums::ValueName);
        this->candidates = std::move(rows);
        this->candidatesTableLayout.Arrange();
    }

    void Workspace::ApplyCandidate(std::size_t index) {
        this->main->Apply(this->candidates.at(index));
    }

    data::EventValues Workspace::GetFormValues() const {
        data::EventValues snapshot;
        snapshot.mapValueIdToValue = this->main->GetValues();
        snapshot.mapValueIdToDocumentValue = this->primaryDocument->GetValues();
        for (const auto& document : this->documents) {
            snapshot.documents.push_back(document->GetValues());
        }
        return snapshot;
    }

    data::ValueStore::SubscriptionToken_t Workspace::SubscribeChanged(const data::ValueStore::ChangedFn_t::HandlerFunc_t& handlerFn) {
        return this->changed->Subscribe(handlerFn);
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
        // Порядок экземпляров задаёт композиция. Адреса хранилищ не зависят от роста вектора.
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
                if (index == this->documents.size()) {
                    this->documents.push_back(this->CreateStore({}));
                }
                field->Bind(this->documents.at(index));
                continue;
            }
            const auto id = field->GetDesc().valueId;
            const bool document = id == enums::ValueId::DocumentType || id == enums::ValueId::DocumentDate || id == enums::ValueId::DocumentNumber;
            field->Bind(document ? this->primaryDocument : this->main);
        }
    }

    std::shared_ptr<data::ValueStore> Workspace::CreateStore(data::Values_t mapValueIdToValue) {
        auto store = std::make_shared<data::ValueStore>(std::move(mapValueIdToValue));
        this->subscriptions.push_back(store->Subscribe([changed = this->changed] {
            changed->Invoke();
        }));
        return store;
    }
}