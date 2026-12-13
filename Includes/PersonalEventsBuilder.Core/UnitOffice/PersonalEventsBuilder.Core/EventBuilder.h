#pragma once
#include "Presentation/Tables/PresentedTable.h"
#include "Presentation/Forms/FormModel.h"
#include "EventModeCatalog.h"

#include <functional>
#include <variant>
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class EventBuilder {
    public:
        using CandidateQueryFn_t = std::function<std::vector<CandidateRecord>()>;

        explicit EventBuilder(std::wstring personnelPath);

        //
        // Api
        //
        const presentation::forms::FormLayout_t& GetFormLayout() const;
        presentation::grid::GridLayoutData<std::variant<std::monostate, presentation::tables::PresentedTable>, presentation::grid::RegionKey> GetCandidateLayout() const;
        EventModeCatalog& Catalog() noexcept;
        const EventModeDefinition& SelectedMode() const;
        const model::EventDraft& Draft() const;
        CandidateQueryFn_t ConfirmField(const presentation::forms::FieldValue& fieldValue);
        void SetCandidates(std::vector<CandidateRecord> candidates);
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

            void AddDocument();
            void BindFields(presentation::forms::FormLayout_t& layout, std::size_t first, model::Document& document);
        };

        std::wstring personnelPath;
        EventModeId selectedMode = modes::statuschange::st_TreatmentToMedicalLeave;
        EventModeCatalog eventModeCatalog;
        std::map<std::wstring, ModeState> modesById;
    };
}