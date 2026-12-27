#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/Workspace.h"

#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include "../../Definitions/Personnel.p.h"

#include "Composition/CandidatesTableComposition.p.h"
#include "Composition/FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace {
        constexpr layout::RegionKey candidatesKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable };
    } // namespace

    namespace details {
        datatransfer::core::Transfer CreateCandidateTransfer(enums::RegionId searchField, std::size_t index) {
            using Personnel_t = definitions::Personnel;
            switch (searchField) {
            case Personnel_t::Fields::name.regionId:
                return datatransfer::core::Transfer{ Personnel_t::Transfers::ApplyCandidate(index) };
            case Personnel_t::Fields::reportName.regionId:
                return datatransfer::core::Transfer{ Personnel_t::Transfers::ApplyReportingCandidate(index) };
            default:
                throw std::invalid_argument("Unknown candidate search field");
            }
        }
    } // namespace details

    Workspace::Workspace(const EventModeDefinition& eventModeDefinition)
        : formLayout{ layout::GroupLayout::st_Create(composition::FormComposition::composition, eventModeDefinition.formGroups) }
        , candidatesTableLayout{ layout::GroupLayout::st_Create(
            composition::CandidatesTableComposition::composition,
            eventModeDefinition.candidatesTableGroups,
            this->formLayout.GetLayoutData()
        ) } {
    }

    //
    // Api
    //
    void Workspace::AddDocument() {
        const auto key = this->formLayout.AppendGroup(enums::GroupId::FormExDocument);
        try {
            this->formLayout.Arrange();
        } catch (...) {
            this->formLayout.RemoveGroup(key);
            throw;
        }
    }

    void Workspace::UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField) {
        auto& table = this->candidatesTableLayout.GetContent<content::TableContent>(candidatesKey);
        table.SetData(data, searchField);
        this->candidates = std::move(data);
        this->searchField = searchField;
        this->candidatesTableLayout.Arrange();
    }

    void Workspace::ApplyCandidate(std::size_t index) {
        // Читаем исходную строку до изменения формы.
        if (!this->candidates || index >= this->candidates->RowCount()) {
            throw std::out_of_range("Invalid candidate index");
        }
        definitions::Personnel::Values_t mapRegionIdToValue;
        auto transfer = details::CreateCandidateTransfer(this->searchField, index);
        transfer.Bind(definitions::Personnel::Entities::tbPersonnel, *this->candidates);
        transfer.Bind(definitions::Personnel::Entities::formValues, mapRegionIdToValue);
        transfer.Execute();

        // Применяем значения только к доступным полям текущей формы.
        std::vector<content::FieldContent*> changed;
        for (const auto& entry : this->formLayout.GetLayoutData().entries) {
            auto* field = entry.region.content.FindShared<content::FieldContent>();
            if (!field || field->GetDesc().isReadOnly) {
                continue;
            }
            const auto value = mapRegionIdToValue.find(field->GetDesc().regionId);
            if (value != mapRegionIdToValue.end() && field->SetValue(value->second)) {
                changed.push_back(field);
            }
        }

        // При первом уведомлении все поля уже согласованы.
        for (auto* field : changed) {
            field->NotifyValueChanged();
        }
    }

    FormValues Workspace::GetFormValues() const {
        FormValues formValues;
        this->SaveFormValues(formValues, {});
        return formValues;
    }

    void Workspace::SaveFormValues(FormValues& formValues, std::span<const enums::GroupId> groupIds) const {
        // Для превью читаем все группы, при смене режима сохраняем только общие поля.
        for (const auto& entry : this->formLayout.GetLayoutData().entries) {
            if (!entry.key || (!groupIds.empty() && std::ranges::find(groupIds, entry.key->groupKey.groupId) == groupIds.end())) {
                continue;
            }
            if (const auto* field = entry.region.content.FindShared<content::FieldContent>()) {
                formValues.Set(*entry.key, field->GetValue());
            }
        }
    }

    void Workspace::RestoreFormValues(const FormValues& formValues) {
        for (const auto& entry : this->formLayout.GetLayoutData().entries) {
            if (!entry.key) {
                continue;
            }
            if (const auto* value = formValues.Find(*entry.key)) {
                if (auto* field = entry.region.content.FindShared<content::FieldContent>()) {
                    field->SetValue(*value);
                }
            }
        }
    }

    WorkspaceLayoutData Workspace::GetLayoutData() const & {
        return {
            this->formLayout.GetLayoutData(),
            this->candidatesTableLayout.GetLayoutData(),
        };
    }
}