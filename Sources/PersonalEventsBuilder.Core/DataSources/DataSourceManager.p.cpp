#include "DataSourceManager.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"

#include "../Definitions/Workspace.p.h"
#include "../Candidates/CandidateSource.p.h"

#include <stdexcept>
#include <algorithm>
#include <utility>
#include <format>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core {
    namespace {
        std::filesystem::path WorkbookPath(const std::filesystem::path& primaryPath, WorkbookSpec workbookSpec) {
            return workbookSpec.fileName.empty() ? primaryPath : primaryPath.parent_path() / workbookSpec.fileName;
        }

        std::wstring Query(const DeclensionTableSpec& spec) {
            return std::format(L"SELECT [{}], [Родовий], [Давальний], [Знахідний] FROM {}", spec.keyColumn, spec.query);
        }

        std::wstring Query(const auto& spec) {
            std::wstring columns;
            for (const auto name : spec.schema.Names()) {
                if (!columns.empty()) {
                    columns += L", ";
                }
                columns += std::format(L"[{}]", name);
            }
            return std::format(L"SELECT {} FROM {}", columns, spec.query);
        }

        void ForEachSource(const auto& visit) {
            std::apply([&](const auto&... spec) { (visit(spec), ...); }, definitions::sources);
        }
    }

    DataSourceManager::DataSourceManager(const std::filesystem::path& primaryPath)
        : primaryPath{ primaryPath } {
        // Общий справочник нескольких полей загружаем только один раз.
        auto addTable = [&](const auto& spec) {
            const auto path = WorkbookPath(primaryPath, spec.workbook);
            auto sql = Query(spec);
            const auto found = std::ranges::find(this->tableSources, spec.id, &excel::core::TableSource::id);
            if (found != this->tableSources.end()) {
                if (found->path != path.wstring() || found->sql != sql) {
                    throw std::invalid_argument("Conflicting table definitions");
                }
                return;
            }
            if (std::ranges::find(this->tableSources, path.wstring(), &excel::core::TableSource::path) == this->tableSources.end()) {
                if (!this->fileNames.empty()) {
                    this->fileNames += L", ";
                }
                this->fileNames += path.filename().wstring();
            }
            this->tableSources.push_back({ spec.id, path.wstring(), std::move(sql) });
        };
        ForEachSource([&](const auto& spec) {
            addTable(spec);
            std::apply([&](const auto&... transform) { (addTable(transform.table), ...); }, spec.transforms);
        });
    }

    std::shared_ptr<const CandidateSource> DataSourceManager::GetCandidateSource(std::wstring_view sourceId) const noexcept {
        const auto found = this->sources.find(sourceId);
        return found == this->sources.end() ? nullptr : found->second;
    }

    udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> DataSourceManager::BeginSourceLoad(udk::OperationManager& operationManager) {
        return {
            .operationScope = operationManager.BeginOperation({
                .operationTypeId = static_cast<std::int32_t>(enums::OperationType::LoadSources),
                .detail = this->fileNames,
                .cancellable = true,
            }),
            .execute = [tableSources = this->tableSources, generation = this->tableSnapshotManager.GetNextGeneration()](std::stop_token stopToken) {
                return excel::core::TableSnapshotManager::st_Load(tableSources, generation, stopToken);
            },
            .apply = [this](std::shared_ptr<const excel::core::TableSnapshotSet> tableSnapshotSet) {
                if (!tableSnapshotSet) {
                    throw std::invalid_argument("Missing table snapshot");
                }

                // Публикуем снимок только после подготовки всех источников и их индексов.
                Sources_t prepared;
                ForEachSource([&](const auto& spec) {
                    const auto fileName = WorkbookPath(this->primaryPath, spec.workbook).filename().wstring();
                    auto source = std::make_shared<const CandidateSource>(tableSnapshotSet, spec, fileName);
                    if (!prepared.emplace(spec.id, std::move(source)).second) {
                        throw std::invalid_argument("Duplicate candidate source");
                    }
                });
                this->tableSnapshotManager.Publish(std::move(tableSnapshotSet));
                this->sources.swap(prepared);
            },
        };
    }
}