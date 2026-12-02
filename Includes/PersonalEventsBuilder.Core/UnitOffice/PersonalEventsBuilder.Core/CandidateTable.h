#pragma once
#include <UnitOffice/Excel.Core/HeaderTableView.h>

#include "Model/CandidateColumnDefinition.h"
#include "Model/CandidateColumn.h"
#include "Model/FormColumn.h"

#include <optional>
#include <string>
#include <vector>
#include <map>
#include <set>

namespace unitoffice::personaleventsbuilder::core {
    class CandidateTable {
    public:
        CandidateTable(unitoffice::excel::core::Table table, std::vector<model::CandidateColumnDefinition> candidateColumnDefinitions)
            : table{ std::move(table) }
            , candidateColumnDefinitions{ std::move(candidateColumnDefinitions) } {
            const unitoffice::excel::core::HeaderTableView headerTableView(this->table);
            if (headerTableView.Header().cells.size() != this->candidateColumnDefinitions.size()) {
                throw std::invalid_argument("Candidate column count differs from table width");
            }
            std::set<std::wstring> ids;
            for (size_t index = 0; index < this->candidateColumnDefinitions.size(); ++index) {
                const auto& candidateColumnDefinition = this->candidateColumnDefinitions[index];
                if (candidateColumnDefinition.columnId.empty() || !ids.insert(candidateColumnDefinition.columnId).second) {
                    throw std::invalid_argument("Missing or duplicate candidate column ID");
                }
                if (candidateColumnDefinition.formFieldId && (candidateColumnDefinition.formFieldId->empty() || !this->fieldIndices.emplace(*candidateColumnDefinition.formFieldId, index).second)) {
                    throw std::invalid_argument("Missing or ambiguous candidate field binding");
                }
            }
        }

        //
        // Api
        //
        const model::CandidateColumnDefinition& Column(size_t index) const {
            return this->candidateColumnDefinitions.at(index);
        }

        unitoffice::excel::core::HeaderTableView View() const & {
            return unitoffice::excel::core::HeaderTableView(this->table);
        }

        unitoffice::excel::core::HeaderTableView View() const && = delete;

        // Строит колонки таблицы кандидатов в порядке полей на экране, слева направо.
        // Раскладка формы задаёт начало и ширину колонки, а fieldId определяет, откуда брать заголовок и значения.
        std::vector<model::CandidateColumn> ResolveColumns(const std::map<int, model::FormColumn>& formColumns) const {
            std::vector<model::CandidateColumn> candidateColumns;
            for (const auto& [start, formColumn] : formColumns) {
                // Например, person.rank может быть вторым полем формы и читать данные из четвёртой колонки таблицы.
                const auto binding = this->fieldIndices.find(formColumn.fieldId);

                // Если связи нет, сохраняем место под полем: пустой sourceIndex оставляет заголовок и ячейки пустыми.
                candidateColumns.push_back({
                    start,
                    formColumn.span,
                    formColumn.fieldId,
                    binding == this->fieldIndices.end() ? std::nullopt : std::optional(binding->second)
                    });
            }
            return candidateColumns;
        }

    private:
        unitoffice::excel::core::Table table;
        std::vector<model::CandidateColumnDefinition> candidateColumnDefinitions;

        std::map<std::wstring, size_t> fieldIndices;
    };
}