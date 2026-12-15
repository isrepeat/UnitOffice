#include "UnitOffice/PersonalEventsBuilder.Core/EventBuilder.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"

#include "DataSourceManager.p.h"
#include "CandidateLookup.p.h"
#include "EventWordPreview.p.h"

#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core {
    EventBuilder::EventBuilder(
        std::wstring personnelPath,
        udk::OperationManager& operationManager,
        localization::core::Localization::ProviderFn_t resourceProvider,
        std::function<void()> draftChanged
    )
        : dataSourceManager{ std::make_unique<DataSourceManager>(std::move(personnelPath)) }
        , eventWordPreview{ std::make_shared<EventWordPreview>(std::move(resourceProvider)) }
        , operationManager{ operationManager }
        , draftChanged{ std::move(draftChanged) } {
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
        return presentation::workspace::WorkspacePresentation::st_CreateCandidateLayout(state.layout, state.candidates, state.candidateGroup);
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

    udk::Operation<std::wstring> EventBuilder::BeginPreview(std::wstring directory, bool reload, std::function<void(std::wstring)> apply) {
        // Фиксируем режим и подтверждённые значения до уведомления наблюдателей.
        const auto previewTemplateId = this->SelectedMode().previewTemplateId;
        if (previewTemplateId.empty()) {
            throw std::logic_error("No preview template for this mode");
        }
        auto eventDraft = this->Draft();

        // Заменяем предыдущий запрос, не прерывая отслеживание операции.
        auto operationScope = this->operationManager.BeginOperation({
            .operationTypeId = static_cast<std::int32_t>(enums::OperationType::RenderPreview),
            .detail = previewTemplateId,
            .cancellable = true,
        });
        this->operationManager.CancelOperation(std::exchange(this->lastPreviewRenderOperationId, operationScope.Id()));

        return {
            .operationScope = std::move(operationScope),
            .execute = [
                eventWordPreview = this->eventWordPreview,
                directory = std::move(directory),
                previewTemplateId,
                eventDraft = std::move(eventDraft),
                reload
            ](std::stop_token stopToken) {
                return eventWordPreview->Render(directory, previewTemplateId, eventDraft, reload, stopToken);
            },
            .apply = std::move(apply),
        };
    }

    udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> EventBuilder::BeginSourceLoad() {
        return this->dataSourceManager->BeginSourceLoad(this->operationManager);
    }

    std::optional<udk::Operation<std::vector<CandidateRecord>>> EventBuilder::ConfirmField(const presentation::forms::FieldValue& fieldValue) {
        // 1. Проверяем необходимость поиска.
        const auto candidateGroup = this->modesById.at(this->selectedMode.value).SearchGroup(fieldValue);
        if (candidateGroup == enums::CandidateGroup::None) {
            return {};
        }

        // 2. Получаем загруженную таблицу.
        const auto& source = this->dataSourceManager->GetSource(candidateGroup);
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
        this->operationManager.CancelOperation(std::exchange(this->lastCandidateSearchOperationId, operationScope.Id()));

        // 5. Возвращаем описание операции.
        return udk::Operation<std::vector<CandidateRecord>>{
            .operationScope = std::move(operationScope),
            .execute = [lookupTable = std::move(lookupTable), text = fieldValue.Get()](std::stop_token stopToken) {
                return CandidateLookup::st_Find(*lookupTable, text, stopToken);
            },
            .apply = [this, candidateGroup](std::vector<CandidateRecord> candidates) {
                auto& state = this->modesById.at(this->selectedMode.value);
                state.candidateGroup = candidateGroup;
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
        for (const auto& entry : state.layout.entries) {
            const auto* field = std::get_if<presentation::forms::FormFieldDesc>(&entry.region.data);
            if (!field || field->isReadOnly) {
                continue;
            }
            const auto reader = field->fieldBinding.CandidateFor(state.candidateGroup);
            if (reader && field->fieldValue->Set(reader(candidates[index]))) {
                changed.push_back(field->fieldValue);
            }
        }

        // Все поля обновлены до первого уведомления представления.
        for (const auto& fieldValue : changed) {
            fieldValue->Notify();
        }
        if (!changed.empty() && this->draftChanged) {
            this->draftChanged();
        }
    }

    void EventBuilder::AddDocument() {
        this->modesById.at(this->selectedMode.value).AddDocument();
        if (this->draftChanged) {
            this->draftChanged();
        }
    }

    void EventBuilder::SelectMode(const EventModeId& eventModeId) {
        const auto& mode = this->eventModeCatalog.Find(eventModeId);
        if (!this->modesById.contains(mode.id.value)) {
            ModeState state;
            // Сохранённые раскладки других режимов не меняют активный предпросмотр.
            state.onValueChanged = std::make_shared<presentation::forms::FieldValue::ChangedFn_t>([this, modeId = mode.id] {
                if (this->selectedMode == modeId && this->draftChanged) {
                    this->draftChanged();
                }
            });
            state.layout = presentation::workspace::WorkspacePresentation::st_CreateFormLayout(mode.formGroups);
            state.BindFields(state.layout, 0, state.eventDraft->primaryDocument);
            for (const auto group : mode.formGroups) {
                if (group == enums::GroupId::FormExDocument) {
                    state.AddDocument();
                }
            }
            this->modesById.emplace(mode.id.value, std::move(state));
        }
        this->operationManager.CancelOperation(std::exchange(this->lastCandidateSearchOperationId, 0));
        this->operationManager.CancelOperation(std::exchange(this->lastPreviewRenderOperationId, 0));
        if (this->selectedMode != mode.id) {
            this->selectedMode = mode.id;
            if (this->draftChanged) {
                this->draftChanged();
            }
        }
    }

    enums::CandidateGroup EventBuilder::ModeState::SearchGroup(const presentation::forms::FieldValue& fieldValue) const noexcept {
        for (const auto& entry : this->layout.entries) {
            const auto* field = std::get_if<presentation::forms::FormFieldDesc>(&entry.region.data);
            if (field && field->triggersCandidateSearch && field->fieldValue.get() == &fieldValue) {
                return field->fieldBinding.candidateGroup;
            }
        }
        return enums::CandidateGroup::None;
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
            field->triggersCandidateSearch = !field->isReadOnly && field->fieldBinding.search;
            auto& fieldValue = values[&value];
            if (!fieldValue) {
                fieldValue = std::make_shared<presentation::forms::FieldValue>(std::shared_ptr<std::wstring>{ this->eventDraft, &value });
            }
            field->fieldValue = fieldValue;
            field->onValueChanged = this->onValueChanged;
        }
    }
}