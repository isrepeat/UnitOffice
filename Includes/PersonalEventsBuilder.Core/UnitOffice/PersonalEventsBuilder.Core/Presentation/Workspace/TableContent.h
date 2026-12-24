#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../Table/TableGeometry.h"
#include "../Grid/GridArea.h"

#include <stdexcept>

#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct TableContent {
        std::shared_ptr<const excel::core::Table<std::wstring>> data;
        table::TableGeometry geometry;

        grid::GridArea Bounds() const {
            if (!this->data || this->geometry.columns.size() != this->data->ColumnCount() ||
                this->geometry.rows.size() != this->data->RowCount()) {
                throw std::invalid_argument("Table data does not match geometry");
            }
            return this->geometry.Bounds();
        }
    };
}