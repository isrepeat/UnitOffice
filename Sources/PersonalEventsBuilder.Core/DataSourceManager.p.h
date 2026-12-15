#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotManager.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateGroup.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Operation.h"

#include "LookupTable.p.h"

#include <filesystem>
#include <utility>
#include <format>
#include <array>

namespace unitoffice::personaleventsbuilder::core {
    class DataSourceManager {
    public:
        struct Source {
            std::wstring fileName;
            std::shared_ptr<const LookupTable> lookupTable;
        };

        explicit DataSourceManager(const std::filesystem::path& personnelPath)
            : personnel{ personnelPath.filename().wstring() }
            , hospitals{ L"Установи.xlsx" }
            , tableSources{
                DataSourceManager::st_CreateSource(
                    L"Personnel",
                    personnelPath,
                    st_personnelColumns,
                    L"[ОС$] ORDER BY [Прізвище, ім’я, по батькові], [ІПН]"
                ),
                DataSourceManager::st_CreateSource(
                    L"Hospitals",
                    personnelPath.parent_path() / this->hospitals.fileName,
                    st_hospitalColumns,
                    L"[Лікувальні Заклади$B5:F1048576] WHERE [Група установи] = 'Hospital' ORDER BY [Назва]"
                ),
            } {
        }

        const Source& GetSource(enums::CandidateGroup candidateGroup) const noexcept {
            return candidateGroup == enums::CandidateGroup::Hospital ? this->hospitals : this->personnel;
        }

        udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> BeginSourceLoad(udk::OperationManager& operationManager) {
            return {
                .operationScope = operationManager.BeginOperation({
                    .operationTypeId = static_cast<std::int32_t>(enums::OperationType::LoadSources),
                    .detail = this->personnel.fileName + L", " + this->hospitals.fileName,
                    .cancellable = true,
                }),
                .execute = [tableSources = this->tableSources, generation = this->tableSnapshotManager.GetNextGeneration()](std::stop_token stopToken) {
                    return excel::core::TableSnapshotManager::st_Load(tableSources, generation, stopToken);
                },
                .apply = [this](std::shared_ptr<const excel::core::TableSnapshotSet> tableSnapshotSet) {
                    // Проверяем схему до замены рабочего снимка. Поиск удерживает таблицу вместе с её индексами.
                    auto personnelTable = DataSourceManager::st_Bind(tableSnapshotSet, L"Personnel", st_personnelColumns);
                    auto hospitalTable = DataSourceManager::st_Bind(tableSnapshotSet, L"Hospitals", st_hospitalColumns);
                    this->tableSnapshotManager.Publish(std::move(tableSnapshotSet));
                    this->personnel.lookupTable = std::move(personnelTable);
                    this->hospitals.lookupTable = std::move(hospitalTable);
                },
            };
        }

    private:
        static excel::core::TableSource st_CreateSource(
            std::wstring id,
            const std::filesystem::path& path,
            std::span<const LookupTable::Column> columns,
            std::wstring_view from
        ) {
            std::wstring projection;
            for (const auto& column : columns) {
                if (!projection.empty()) {
                    projection += L", ";
                }
                projection += std::format(L"[{}]", column.header);
            }
            return { std::move(id), path.wstring(), std::format(L"SELECT {} FROM {}", projection, from) };
        }

        static std::shared_ptr<const LookupTable> st_Bind(
            const std::shared_ptr<const excel::core::TableSnapshotSet>& tableSnapshotSet,
            const std::wstring& id,
            std::span<const LookupTable::Column> columns
        ) {
            const auto& table = tableSnapshotSet->GetTable(id);
            return std::make_shared<const LookupTable>(
                std::shared_ptr<const excel::core::Table<std::wstring>>{ tableSnapshotSet, &table },
                columns
            );
        }

    private:
        static constexpr LookupTable::Column st_personnelColumns[] = {
            { L"Прізвище, ім’я, по батькові", &CandidateRecord::name },
            { L"Військове звання фактично", &CandidateRecord::rank },
            { L"ІПН", &CandidateRecord::taxId },
            { L"Код посади", &CandidateRecord::positionCode },
            { L"Посада", &CandidateRecord::positionTitle },
        };
        static constexpr LookupTable::Column st_hospitalColumns[] = {
            { L"Назва", &CandidateRecord::sourcePlace },
            { L"Позначення", &CandidateRecord::sourcePlaceShortName },
        };

        Source personnel;
        Source hospitals;
        std::array<excel::core::TableSource, 2> tableSources;
        excel::core::TableSnapshotManager tableSnapshotManager;
    };
}