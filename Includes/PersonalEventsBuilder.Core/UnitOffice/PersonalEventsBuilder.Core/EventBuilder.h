#pragma once
#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormModel.h"
#include "Udk/Operation.h"
#include "EventModeCatalog.h"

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

    class EventBuilder {
    public:
        EventBuilder(std::wstring personnelPath, udk::OperationManager& operationManager);
        ~EventBuilder();

        //
        // Api
        //
        const presentation::forms::FormLayout_t& GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        const model::EventDraft& Draft() const;
        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad();
        std::optional<udk::Operation<std::vector<CandidateRecord>>> ConfirmField(const presentation::forms::FieldValue& fieldValue);
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void SelectMode(const EventModeId& eventModeId);

    private:
        struct ModeState {
            std::shared_ptr<model::EventDraft> eventDraft = std::make_shared<model::EventDraft>();
            presentation::forms::FormLayout_t layout;

            std::vector<CandidateRecord> candidates;

            struct CandidateTarget {
                std::shared_ptr<presentation::forms::FieldValue> fieldValue;
                std::wstring CandidateRecord::*member;
            };
            std::vector<CandidateTarget> targets;

            void BindCandidate(const model::Person& person);
            void AddDocument();
            void BindFields(presentation::forms::FormLayout_t& layout, std::size_t first, model::Document& document);
        };

        std::unique_ptr<DataSourceManager> dataSourceManager;
        udk::OperationManager& operationManager;

        EventModeId selectedMode = modes::statuschange::st_TreatmentToMedicalLeave;
        std::uint64_t searchId{};
        EventModeCatalog eventModeCatalog;
        std::map<std::wstring, ModeState> modesById;
    };
}