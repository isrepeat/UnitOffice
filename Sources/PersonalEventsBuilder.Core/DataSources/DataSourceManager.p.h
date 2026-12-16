#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotManager.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Operation.h"

#include <string_view>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class CandidateSource;

    class DataSourceManager {
    public:
        explicit DataSourceManager(const std::filesystem::path& primaryPath);

        std::shared_ptr<const CandidateSource> GetCandidateSource(std::wstring_view sourceId) const noexcept;
        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad(udk::OperationManager& operationManager);

    private:
        using Sources_t = std::map<std::wstring, std::shared_ptr<const CandidateSource>, std::less<>>;

        std::filesystem::path primaryPath;
        std::wstring fileNames;
        std::vector<excel::core::TableSource> tableSources;
        excel::core::TableSnapshotManager tableSnapshotManager;
        Sources_t sources;
    };
}