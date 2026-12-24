#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Framework/Grid/GridArea.h"
#include "../Table/TableGeometry.h"

#include <stdexcept>
#include <utility>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    struct TableContent {
        std::shared_ptr<const excel::core::Table<std::wstring>> data;
        table::TableGeometry geometry;
        std::vector<std::wstring> captions;

        void SetData(std::shared_ptr<const excel::core::Table<std::wstring>> value) {
            if (!value || value->ColumnCount() != this->geometry.columns.size()) {
                throw std::invalid_argument("Table data does not match columns");
            }
            this->geometry.RecalculateRows(value->RowCount());
            this->data = std::move(value);
        }

        framework::grid::GridArea Bounds() const {
            if (!this->data || this->geometry.columns.size() != this->data->ColumnCount() ||
                this->geometry.rows.size() != this->data->RowCount()) {
                throw std::invalid_argument("Table data does not match geometry");
            }
            return this->geometry.Bounds();
        }
    };
}