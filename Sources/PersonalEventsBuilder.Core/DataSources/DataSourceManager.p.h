#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotManager.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateGroup.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Operation.h"

#include <filesystem>
#include <memory>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    class CandidateSource;

    class DataSourceManager {
    public:
        explicit DataSourceManager(const std::filesystem::path& personnelPath);

        std::shared_ptr<const CandidateSource> GetCandidateSource(enums::CandidateGroup candidateGroup) const noexcept;
        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad(udk::OperationManager& operationManager);

    private:
        std::wstring personnelFile;
        std::wstring hospitalFile{ L"Установи.xlsx" };
        std::array<excel::core::TableSource, 5> tableSources;
        excel::core::TableSnapshotManager tableSnapshotManager;
        std::shared_ptr<const CandidateSource> personnel;
        std::shared_ptr<const CandidateSource> hospitals;
    };
}