#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Layout/GroupLayout.h"
#include "../../Modes/EventModeDefinition.h"

#include "WorkspaceLayoutData.h"
#include "FormValues.h"

#include <cstddef>
#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    class Workspace {
    public:
        explicit Workspace(const EventModeDefinition& eventModeDefinition);

        //
        // Api
        //
        void ApplyCandidate(std::size_t index);
        void AddDocument();
        void UpdateCandidates(std::shared_ptr<const excel::core::Table<std::wstring>> data, enums::RegionId searchField);
        FormValues GetFormValues() const;
        void SaveFormValues(FormValues& formValues, std::span<const enums::GroupId> groupIds) const;
        void RestoreFormValues(const FormValues& formValues);
        WorkspaceLayoutData GetLayoutData() const &;
        WorkspaceLayoutData GetLayoutData() const && = delete;

    private:
        layout::GroupLayout formLayout;
        layout::GroupLayout candidatesTableLayout;
        std::shared_ptr<const excel::core::Table<std::wstring>> candidates;
        enums::RegionId searchField{};
    };
}