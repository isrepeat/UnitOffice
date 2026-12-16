#include "DataSourceManager.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"

#include "../Candidates/CandidateSources.p.h"

#include "PersonnelForms.p.h"

#include <stdexcept>
#include <utility>
#include <format>

namespace unitoffice::personaleventsbuilder::core {
    namespace {
        excel::core::TableSource CreateSource(const std::filesystem::path& path, const auto& spec, std::wstring_view from) {
            std::wstring projection;
            for (const auto name : spec.schema.Names()) {
                if (!projection.empty()) {
                    projection += L", ";
                }
                projection += std::format(L"[{}]", name);
            }
            return { spec.tableId, path.wstring(), std::format(L"SELECT {} FROM {}", projection, from) };
        }
    }

    DataSourceManager::DataSourceManager(const std::filesystem::path& personnelPath)
        : personnelFile{ personnelPath.filename().wstring() }
        , tableSources{
            CreateSource(
                personnelPath,
                sources::personnel,
                L"[ОС$] ORDER BY [Прізвище, ім’я, по батькові], [ІПН]"
            ),
            { L"Names", personnelPath.wstring(), L"SELECT [ІПН], [Родовий], [Давальний], [Знахідний] FROM [АЛФ$]" },
            { L"Ranks", personnelPath.wstring(), L"SELECT [Звання], [Родовий], [Давальний], [Знахідний] FROM [Звання$]" },
            { L"Positions", personnelPath.wstring(), L"SELECT [Код], [Родовий], [Давальний], [Знахідний] FROM [Посади$]" },
            CreateSource(
                personnelPath.parent_path() / this->hospitalFile,
                sources::hospitals,
                L"[Лікувальні Заклади$B5:F1048576] WHERE [Група установи] = 'Hospital' ORDER BY [Назва]"
            ),
        } {
    }

    std::shared_ptr<const CandidateSource> DataSourceManager::GetCandidateSource(enums::CandidateGroup candidateGroup) const noexcept {
        switch (candidateGroup) {
        case enums::CandidateGroup::Person:
        case enums::CandidateGroup::ReportAuthor:
            return this->personnel;
        case enums::CandidateGroup::Hospital:
            return this->hospitals;
        default:
            return {};
        }
    }

    udk::Operation<std::shared_ptr<const excel::core::TableSnapshotSet>> DataSourceManager::BeginSourceLoad(udk::OperationManager& operationManager) {
        return {
            .operationScope = operationManager.BeginOperation({
                .operationTypeId = static_cast<std::int32_t>(enums::OperationType::LoadSources),
                .detail = this->personnelFile + L", " + this->hospitalFile,
                .cancellable = true,
            }),
            .execute = [tableSources = this->tableSources, generation = this->tableSnapshotManager.GetNextGeneration()](std::stop_token stopToken) {
                return excel::core::TableSnapshotManager::st_Load(tableSources, generation, stopToken);
            },
            .apply = [this](std::shared_ptr<const excel::core::TableSnapshotSet> tableSnapshotSet) {
                if (!tableSnapshotSet) {
                    throw std::invalid_argument("Missing table snapshot");
                }

                // Проверяем схему до замены рабочего снимка. Поиск удерживает таблицу вместе с её индексами.
                auto personnelSource = std::make_shared<const CandidateSource>(
                    tableSnapshotSet,
                    sources::personnel,
                    this->personnelFile,
                    PersonnelForms{ *tableSnapshotSet }
                );
                auto hospitalSource = std::make_shared<const CandidateSource>(tableSnapshotSet, sources::hospitals, this->hospitalFile);
                this->tableSnapshotManager.Publish(std::move(tableSnapshotSet));
                this->personnel = std::move(personnelSource);
                this->hospitals = std::move(hospitalSource);
            },
        };
    }
}