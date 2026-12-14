#pragma once
#include "TableSnapshotSet.h"
#include "TableSource.h"
#include "Workbook.h"

#include <memory>

namespace unitoffice::excel::core {
    class TableSnapshotManager {
    public:
        //
        // Api
        //
        // Чтение и публикация происходят в потоке владельца. Поиск удерживает свою версию.
        std::shared_ptr<const TableSnapshotSet> GetCurrent() const noexcept {
            return this->tableSnapshotSet;
        }

        std::uint64_t GetNextGeneration() const noexcept {
            return this->tableSnapshotSet ? this->tableSnapshotSet->GetGeneration() + 1 : 1;
        }

        void Publish(std::shared_ptr<const TableSnapshotSet> tableSnapshotSet) {
            if (!tableSnapshotSet) {
                throw std::invalid_argument("Missing table snapshot");
            }
            if (tableSnapshotSet->GetGeneration() != this->GetNextGeneration()) {
                throw std::logic_error("Stale table snapshot");
            }
            this->tableSnapshotSet = std::move(tableSnapshotSet);
        }

        // Новый набор собирается в фоне без обращения к активной версии.
        static std::shared_ptr<const TableSnapshotSet> st_Load(
            std::span<const TableSource> tableSources,
            std::uint64_t generation,
            std::stop_token stopToken
        ) {
            TableSnapshotSet::Tables_t tables;
            for (const auto& tableSource : tableSources) {
                if (stopToken.stop_requested()) {
                    return {};
                }
                auto table = Workbook::st_Query(tableSource.path, tableSource.sql, {}, stopToken);
                if (stopToken.stop_requested()) {
                    return {};
                }
                if (!tables.emplace(tableSource.id, std::move(table)).second) {
                    throw std::invalid_argument("Duplicate table source");
                }
            }
            return std::make_shared<const TableSnapshotSet>(generation, std::move(tables));
        }

    private:
        std::shared_ptr<const TableSnapshotSet> tableSnapshotSet;
    };
}