#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "PersonnelLookup.p.h"

#include <filesystem>
#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder(std::wstring personnelPath, operations::OperationManager& operationManager)
        : personnelPath{ std::move(personnelPath) }
        , operationManager{ operationManager } {
        this->SelectMode(this->selectedMode);
    }

    //
    // Api
    //
    const presentation::forms::FormLayout_t& EventBuilder::GetFormLayout() const {
        return this->modesById.at(this->selectedMode.value).layout;
    }

    presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> EventBuilder::GetCandidateLayout() const {
        const auto& state = this->modesById.at(this->selectedMode.value);
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(state.layout, state.candidates);
    }

    EventModeCatalog& EventBuilder::Catalog() noexcept {
        return this->eventModeCatalog;
    }

    const EventModeDefinition& EventBuilder::SelectedMode() const {
        return this->eventModeCatalog.Find(this->selectedMode);
    }

    const model::EventDraft& EventBuilder::Draft() const {
        return *this->modesById.at(this->selectedMode.value).eventDraft;
    }

    std::optional<EventBuilder::CandidateQuery> EventBuilder::ConfirmField(const presentation::forms::FieldValue& fieldValue) {
        const auto& field = fieldValue.Get();
        if (!PersonnelLookup::Matches(this->Draft(), field)) {
            return {};
        }
        // Новый поиск принимает блокировку до освобождения предыдущей.
        auto operationScope = this->operationManager.BeginOperation({
            .titleKey = L"Tr_SearchCandidates",
            .detail = std::filesystem::path{ this->personnelPath }.filename().wstring(),
            .operationResources = enums::OperationResource::Candidates,
            .cancellable = true,
        });
        this->operationManager.CancelOperation(std::exchange(this->searchId, operationScope.Id()), true);
        auto stopToken = operationScope.StopToken();
        return CandidateQuery{
            std::move(operationScope),
            [path = this->personnelPath, text = field, stopToken] {
                return PersonnelLookup::Find(path, text, stopToken);
            },
        };
    }

    void EventBuilder::SetCandidates(std::vector<CandidateRecord> candidates) {
        this->modesById.at(this->selectedMode.value).candidates = std::move(candidates);
    }

    void EventBuilder::ApplyCandidate(std::size_t index) {
        auto& state = this->modesById.at(this->selectedMode.value);
        const auto& candidates = state.candidates;
        if (index >= candidates.size()) {
            throw std::out_of_range("Invalid candidate index");
        }
        std::vector<std::shared_ptr<presentation::forms::FieldValue>> changed;
        for (const auto& [fieldValue, member] : state.targets) {
            if (fieldValue->Set(candidates[index].*member)) {
                changed.push_back(fieldValue);
            }
        }

        // Все поля обновлены до первого уведомления представления.
        for (const auto& fieldValue : changed) {
            fieldValue->Notify();
        }
    }

    void EventBuilder::AddDocument() {
        this->modesById.at(this->selectedMode.value).AddDocument();
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        if (!this->modesById.contains(mode.id.value)) {
            ModeState state;
            state.layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
            state.BindFields(state.layout, 0, state.eventDraft->primaryDocument);
            for (const auto group : mode.formGroups) {
                if (group == enums::GroupId::FormExDocument) {
                    state.AddDocument();
                }
            }
            this->modesById.emplace(mode.id.value, std::move(state));
        }
        this->operationManager.CancelOperation(std::exchange(this->searchId, 0), true);
        this->selectedMode = mode.id;
    }

    void EventBuilder::ModeState::AddDocument() {
        auto nextLayout = this->layout;
        presentation::workspace::WorkspacePresentation::st_AppendDocument(nextLayout);
        auto& document = this->eventDraft->documents.emplace_back();
        try {
            this->BindFields(nextLayout, this->layout.entries.size(), document);
        } catch (...) {
            this->eventDraft->documents.pop_back();
            throw;
        }
        this->layout = std::move(nextLayout);
    }

    void EventBuilder::ModeState::BindFields(presentation::forms::FormLayout_t& layout, std::size_t first, model::Document& document) {
        // Адреса полей сохраняются при добавлении документов в конец deque.
        std::map<std::wstring*, std::shared_ptr<presentation::forms::FieldValue>> values;
        for (auto index = first; index < layout.entries.size(); ++index) {
            auto* field = std::get_if<presentation::forms::FormFieldDesc>(&layout.entries[index].region.data);
            if (!field) {
                continue;
            }
            auto& value = field->fieldBinding.resolve(*this->eventDraft, document);
            const auto column = PersonnelLookup::Column(*this->eventDraft, value);
            if (column) {
                field->fieldBinding.candidate = column;
            }
            auto& fieldValue = values[&value];
            if (!fieldValue) {
                fieldValue = std::make_shared<presentation::forms::FieldValue>(std::shared_ptr<std::wstring>{ this->eventDraft, &value });
                if (!field->isReadOnly && column) {
                    this->targets.push_back({ fieldValue, column });
                }
            }
            field->fieldValue = fieldValue;
        }
    }
}