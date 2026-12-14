#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotManager.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Operation.h"

#include "PersonnelTable.p.h"

#include <filesystem>
#include <utility>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    class DataSourceManager {
    public:
        explicit DataSourceManager(std::wstring personnelPath)
            : personnelFileName{ std::filesystem::path{ personnelPath }.filename().wstring() }
            , tableSources{ excel::core::TableSource{
                .id = L"Personnel",
                .path = std::move(personnelPath),
                .sql = PersonnelTable::st_GetSql(),
            } } {
        }

        //
        // Api
        //
        const std::wstring& GetPersonnelFileName() const noexcept {
            return this->personnelFileName;
        }

        std::shared_ptr<const PersonnelTable> GetPersonnel() const noexcept {
            return this->personnelTable;
        }

        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad(udk::OperationManager& operationManager) {
            return {
                .operationScope = operationManager.BeginOperation({
                    .operationTypeId = static_cast<std::int32_t>(enums::OperationType::LoadSources),
                    .detail = this->GetPersonnelFileName(),
                    .cancellable = true,
                }),
                .execute = [tableSources = this->tableSources, generation = this->tableSnapshotManager.GetNextGeneration()](std::stop_token stopToken) {
                    return excel::core::TableSnapshotManager::st_Load(tableSources, generation, stopToken);
                },
                .apply = [this](std::shared_ptr<const excel::core::TableSnapshotSet> tableSnapshotSet) {
                    // Проверяем схему до замены рабочего снимка. Поиск удерживает таблицу вместе с её индексами.
                    const auto& table = tableSnapshotSet->GetTable(L"Personnel");
                    auto personnelTable = std::make_shared<const PersonnelTable>(
                        std::shared_ptr<const excel::core::Table<std::wstring>>{ tableSnapshotSet, &table }
                    );
                    this->tableSnapshotManager.Publish(std::move(tableSnapshotSet));
                    this->personnelTable = std::move(personnelTable);
                },
            };
        }

    private:
        std::wstring personnelFileName;
        std::array<excel::core::TableSource, 1> tableSources;
        excel::core::TableSnapshotManager tableSnapshotManager;
        std::shared_ptr<const PersonnelTable> personnelTable;
    };
}