#pragma once
#include <UnitOffice/Localization.Core/Localization.h>

#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormModel.h"
#include "Candidates/Candidates.h"
#include "Udk/Operation.h"
#include "EventModeCatalog.h"

#include <functional>
#include <optional>
#include <variant>
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace unitoffice::excel::core {
    class TableSnapshotSet;
}

namespace unitoffice::personaleventsbuilder::core {
    class DataSourceManager;
    class EventWordPreview;

    class EventBuilder {
    public:
        EventBuilder(
            std::wstring personnelPath,
            udk::OperationManager& operationManager,
            localization::core::Localization::ProviderFn_t resourceProvider,
            std::function<void()> draftChanged = {}
        );
        ~EventBuilder();

        //
        // Api
        //
        const presentation::forms::FormLayout_t& GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        const model::EventDraft& Draft() const;
        udk::Operation<std::wstring> BeginPreview(std::wstring directory, bool reload, std::function<void(std::wstring)> apply);
        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad();
        std::optional<udk::Operation<Candidates_t>> ConfirmField(const presentation::forms::FieldValue& fieldValue);
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        struct ModeState {
            std::shared_ptr<model::EventDraft> eventDraft = std::make_shared<model::EventDraft>();
            presentation::forms::FormLayout_t layout;
            std::shared_ptr<presentation::forms::FieldValue::ChangedFn_t> onValueChanged;

            Candidates_t candidates;

            enums::CandidateGroup candidateGroup{};

            const presentation::forms::FieldBinding* SearchBinding(const presentation::forms::FieldValue& fieldValue) const noexcept;
            void AddDocument();
            void BindFields(presentation::forms::FormLayout_t& layout, std::size_t first, model::Document& document);
        };

        std::unique_ptr<DataSourceManager> dataSourceManager;
        std::shared_ptr<EventWordPreview> eventWordPreview;
        udk::OperationManager& operationManager;
        std::function<void()> draftChanged;

        EventModeId selectedMode = modes::statuschange::st_TreatmentToMedicalLeave;
        std::uint64_t lastCandidateSearchOperationId{};
        std::uint64_t lastPreviewRenderOperationId{};
        EventModeCatalog eventModeCatalog;
        std::map<std::wstring, ModeState> modesById;
    };
}