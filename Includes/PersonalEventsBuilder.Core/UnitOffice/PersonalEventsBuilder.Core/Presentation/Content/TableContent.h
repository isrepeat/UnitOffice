#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../../Framework/Grid/Geometry/GridGeometry.h"

#include <functional>
#include <stdexcept>
#include <utility>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    struct TableContent {
        using Table_t = excel::core::Table<std::wstring>;
        using Geometry_t = framework::grid::geometry::GridGeometry;

        std::shared_ptr<const Table_t> data;
        Geometry_t geometry;
        std::vector<std::wstring> captions;

        using Arrange_t = std::function<Geometry_t(const Table_t&, std::vector<std::wstring>&)>;

        TableContent(Table_t table, Arrange_t arrange)
            : arrange{ std::move(arrange) } {
            this->SetData(std::make_shared<const Table_t>(std::move(table)));
        }

        void SetData(std::shared_ptr<const Table_t> value) {
            if (!value) {
                throw std::invalid_argument("Missing table data");
            }

            // Публикуем только согласованный снимок данных, заголовков и геометрии.
            std::vector<std::wstring> headers;
            auto next = this->arrange(*value, headers);
            if (next.columns.size() != value->ColumnCount() || next.rows.size() != value->RowCount() + 1) {
                throw std::invalid_argument("Table data does not match grid");
            }
            this->geometry = std::move(next);
            this->captions = std::move(headers);
            this->data = std::move(value);
        }

        framework::grid::geometry::GridArea Bounds() const {
            if (!this->data || this->geometry.columns.size() != this->data->ColumnCount() ||
                this->geometry.rows.size() != this->data->RowCount() + 1) {
                throw std::invalid_argument("Table data does not match geometry");
            }
            return this->geometry.Bounds();
        }

    private:
        Arrange_t arrange;
    };
}