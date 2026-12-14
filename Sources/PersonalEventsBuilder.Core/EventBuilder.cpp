#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"

#include "DataSourceManager.p.h"
#include "CandidateLookup.p.h"

#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder(std::wstring personnelPath, udk::OperationManager& operationManager)
        : dataSourceManager{ std::make_unique<DataSourceManager>(std::move(personnelPath)) }
        , operationManager{ operationManager } {
        this->SelectMode(this->selectedMode);
    }

    EventBuilder::~EventBuilder() = default;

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

    udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> EventBuilder::BeginSourceLoad() {
        return this->dataSourceManager->BeginSourceLoad(this->operationManager);
    }

    std::optional<udk::Operation<std::vector<CandidateRecord>>> EventBuilder::ConfirmField(const presentation::forms::FieldValue& fieldValue) {
        // 1. Проверяем необходимость поиска.
        const auto& field = fieldValue.Get();
        const auto candidateLookup = CandidateLookup::st_Resolve(this->Draft(), field);
        if (!candidateLookup.TriggersSearch(field)) {
            return {};
        }

        // 2. Получаем загруженную таблицу.
        const auto& source = this->dataSourceManager->GetSource(candidateLookup);
        auto lookupTable = source.lookupTable;
        if (!lookupTable) {
            return {};
        }

        // 3. Регистрируем новый поиск до отмены предыдущего, чтобы таблица оставалась заблокированной.
        auto operationScope = this->operationManager.BeginOperation({
            .operationTypeId = static_cast<std::int32_t>(enums::OperationType::SearchCandidates),
            .detail = source.fileName,
            .cancellable = true,
        });

        // 4. Сохраняем идентификатор нового поиска и запрашиваем отмену предыдущего.
        this->operationManager.CancelOperation(std::exchange(this->searchId, operationScope.Id()));

        // 5. Возвращаем описание операции.
        return udk::Operation<std::vector<CandidateRecord>>{
            .operationScope = std::move(operationScope),
            .execute = [lookupTable = std::move(lookupTable), text = field](std::stop_token stopToken) {
                return CandidateLookup::st_Find(*lookupTable, text, stopToken);
            },
            .apply = [this, trigger = candidateLookup.trigger](std::vector<CandidateRecord> candidates) {
                auto& state = this->modesById.at(this->selectedMode.value);
                state.BindCandidate(*trigger);
                state.candidates = std::move(candidates);
            },
        };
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
        this->operationManager.CancelOperation(std::exchange(this->searchId, 0));
        this->selectedMode = mode.id;
    }

    void EventBuilder::ModeState::BindCandidate(const std::wstring& trigger) {
        // Колонки и поля заполнения меняются вместе с результатами завершённого поиска.
        this->targets.clear();
        for (auto& entry : this->layout.entries) {
            auto* field = std::get_if<presentation::forms::FormFieldDesc>(&entry.region.data);
            if (!field) {
                continue;
            }
            const auto candidateLookup = CandidateLookup::st_Resolve(*this->eventDraft, field->fieldValue->Get());
            if (!candidateLookup.trigger) {
                continue;
            }
            const auto column = candidateLookup.trigger == &trigger ? candidateLookup.column : nullptr;
            field->fieldBinding.candidate = column;
            if (!field->isReadOnly && column) {
                this->targets.push_back({ field->fieldValue, column });
            }
        }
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
            field->triggersCandidateSearch = !field->isReadOnly && CandidateLookup::st_Resolve(*this->eventDraft, value).TriggersSearch(value);
            auto& fieldValue = values[&value];
            if (!fieldValue) {
                fieldValue = std::make_shared<presentation::forms::FieldValue>(std::shared_ptr<std::wstring>{ this->eventDraft, &value });
            }
            field->fieldValue = fieldValue;
        }
    }
}