#pragma once
#include <UnitOffice/Excel.Core/TableSnapshotManager.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateGroup.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/OperationType.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Operation.h"

#include "LookupTable.p.h"

#include <unordered_map>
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
                { L"Names", personnelPath.wstring(), L"SELECT [ІПН], [Родовий], [Давальний], [Знахідний] FROM [АЛФ$]" },
                { L"Ranks", personnelPath.wstring(), L"SELECT [Звання], [Родовий], [Давальний], [Знахідний] FROM [Звання$]" },
                { L"Positions", personnelPath.wstring(), L"SELECT [Код], [Родовий], [Давальний], [Знахідний] FROM [Посади$]" },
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
                    auto personnelTable = DataSourceManager::st_Bind(
                        tableSnapshotSet,
                        L"Personnel",
                        st_personnelColumns,
                        PersonnelForms{ *tableSnapshotSet }
                    );
                    auto hospitalTable = DataSourceManager::st_Bind(tableSnapshotSet, L"Hospitals", st_hospitalColumns);
                    this->tableSnapshotManager.Publish(std::move(tableSnapshotSet));
                    this->personnel.lookupTable = std::move(personnelTable);
                    this->hospitals.lookupTable = std::move(hospitalTable);
                },
            };
        }

    private:
        class FormsIndex {
        public:
            explicit FormsIndex(const excel::core::Table<std::wstring>& table) {
                if (table.ColumnCount() != 4) {
                    throw std::invalid_argument("Expected a key and three grammatical forms");
                }

                // Все три запроса возвращают ключ и падежи в одинаковом порядке.
                for (std::size_t index = 0; index < table.RowCount(); ++index) {
                    const auto row = table.RowAt(index);
                    if (row[0].empty()) {
                        continue;
                    }
                    const std::array<std::wstring_view, 3> forms{
                        row[1],
                        row[2],
                        row[3]
                    };
                    auto [it, inserted] = this->rows.try_emplace(row[0], forms);
                    // Не выбираем произвольную запись при конфликте форм одного ключа.
                    if (!inserted && it->second != forms) {
                        it->second = {};
                    }
                }
            }

            void Apply(std::wstring_view key, model::DeclinableText& declinableText) const {
                const auto it = this->rows.find(key);
                if (it != this->rows.end() && !declinableText.nominative.empty()) {
                    declinableText.genitive = it->second[0];
                    declinableText.dative = it->second[1];
                    declinableText.accusative = it->second[2];
                }
            }

        private:
            // Снимок удерживается таблицей поиска до завершения всех запросов.
            std::unordered_map<std::wstring_view, std::array<std::wstring_view, 3>> rows;
        };

        struct PersonnelForms {
            FormsIndex names;
            FormsIndex ranks;
            FormsIndex positions;

            explicit PersonnelForms(const excel::core::TableSnapshotSet& tableSnapshotSet)
                : names{ tableSnapshotSet.GetTable(L"Names") }
                , ranks{ tableSnapshotSet.GetTable(L"Ranks") }
                , positions{ tableSnapshotSet.GetTable(L"Positions") } {
            }

            void operator()(CandidateRecord& candidateRecord) const {
                this->names.Apply(candidateRecord.taxId, candidateRecord.name);
                this->ranks.Apply(candidateRecord.rank.nominative, candidateRecord.rank);
                this->positions.Apply(candidateRecord.positionCode, candidateRecord.positionTitle);
            }
        };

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
            std::span<const LookupTable::Column> columns,
            LookupTable::EnrichFn_t enrichFn = {}
        ) {
            const auto& table = tableSnapshotSet->GetTable(id);
            return std::make_shared<const LookupTable>(
                std::shared_ptr<const excel::core::Table<std::wstring>>{ tableSnapshotSet, &table },
                columns,
                std::move(enrichFn)
            );
        }

    private:
        static constexpr LookupTable::Column st_personnelColumns[] = {
            LookupTable::st_Column<&CandidateRecord::name, &model::DeclinableText::nominative>(L"Прізвище, ім’я, по батькові"),
            LookupTable::st_Column<&CandidateRecord::rank, &model::DeclinableText::nominative>(L"Військове звання фактично"),
            LookupTable::st_Column<&CandidateRecord::taxId>(L"ІПН"),
            LookupTable::st_Column<&CandidateRecord::positionCode>(L"Код посади"),
            LookupTable::st_Column<&CandidateRecord::positionTitle, &model::DeclinableText::nominative>(L"Посада"),
        };
        static constexpr LookupTable::Column st_hospitalColumns[] = {
            LookupTable::st_Column<&CandidateRecord::sourcePlace, &model::DeclinableText::nominative>(L"Назва"),
            LookupTable::st_Column<&CandidateRecord::sourcePlaceShortName>(L"Позначення"),
            LookupTable::st_Column<&CandidateRecord::sourcePlace, &model::DeclinableText::genitive>(L"Родовий"),
            LookupTable::st_Column<&CandidateRecord::sourcePlace, &model::DeclinableText::accusative>(L"Знахідний"),
        };

        Source personnel;
        Source hospitals;
        std::array<excel::core::TableSource, 5> tableSources;
        excel::core::TableSnapshotManager tableSnapshotManager;
    };
}