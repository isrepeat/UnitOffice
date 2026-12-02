#pragma once
#include <UnitOffice/Excel.Core/HeaderTableView.h>

#include "Model/CandidateColumn.h"
#include "Model/FormColumn.h"

#include <algorithm>
#include <map>

namespace unitoffice::personaleventsbuilder::core {
    class CandidateTable : public unitoffice::excel::core::Table {
    public:
        CandidateTable(
            const std::map<int, model::FormColumn>& formColumns,
            const unitoffice::excel::core::Table& source
        )
            : Table{ CandidateTable::st_BuildRows(formColumns, source) } {
            for (const auto& [start, formColumn] : formColumns) {
                this->columns.push_back({start, formColumn.span, formColumn.captionResourceKey});
            }
        }

        //
        // Api
        //
        const std::vector<model::CandidateColumn>& Columns() const noexcept {
            return this->columns;
        }

    private:
        static std::vector<Row> st_BuildRows(
            const std::map<int, model::FormColumn>& formColumns,
            const unitoffice::excel::core::Table& source
        );

    private:
        std::vector<model::CandidateColumn> columns;
    };

    //
    // Internal
    //
    inline std::vector<CandidateTable::Row> CandidateTable::st_BuildRows(
        const std::map<int, model::FormColumn>& formColumns,
        const unitoffice::excel::core::Table& source
    ) {
        // Заголовок источника содержит устойчивые ключи полей.
        const unitoffice::excel::core::HeaderTableView view(source);
        const auto& keys = view.Header().cells;
        const auto body = view.Body();
        std::vector<Row> rows(body.size());

        // Строим строки данных в экранном порядке.
        for (const auto& [start, formColumn] : formColumns) {
            const auto found = std::ranges::find(keys, formColumn.fieldId);
            for (size_t i = 0; i < body.size(); ++i) {
                rows[i].cells.push_back(found == keys.end() ? L"" : body[i].cells[found - keys.begin()]);
            }
        }
        return rows;
    }
}