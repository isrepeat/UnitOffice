#pragma once
#include <UnitOffice/Reflaction.Core/ICollectionAccessor.h>
#include <UnitOffice/Excel.Core/Table.h>

#include "../../Framework/Grid/Geometry/GridGeometry.h"

#include <string_view>
#include <functional>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <memory>
#include <string>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    class TableContent final {
    public:
        using Table_t = excel::core::Table<std::wstring>;
        using Data_t = std::shared_ptr<const Table_t>;
        using ArrangeFn_t = std::function<framework::grid::geometry::GridGeometry(Data_t&, std::vector<std::wstring>&)>;

        explicit TableContent(ArrangeFn_t arrangeFn)
            : arrangeFn{ std::move(arrangeFn) } {
            this->Publish({});
        }

        //
        // Api
        //
        const Data_t& GetData() const noexcept {
            return this->data;
        }

        const framework::grid::geometry::GridGeometry& GetGeometry() const noexcept {
            return this->gridGeometry;
        }

        const std::vector<std::wstring>& GetCaptions() const noexcept {
            return this->captions;
        }

        void SetData(Data_t data) {
            if (!data) {
                throw std::invalid_argument("Missing table data");
            }
            this->Publish(std::move(data));
        }

        void SetRows(const reflaction::core::ICollectionAccessor<std::wstring>& rows, std::span<const std::wstring_view> namesByColumn) {
            if (rows.GetColumnCount() != namesByColumn.size()) {
                throw std::invalid_argument("Missing column names");
            }

            // Снимок для WinRT учитывает порядок и состав видимых колонок текущего режима.
            std::vector<std::wstring> names;
            std::vector<Table_t::Row_t> result(rows.GetRowCount(), Table_t::Row_t(this->data->ColumnCount()));
            for (std::size_t index = 0; index < this->data->ColumnCount(); ++index) {
                const auto& name = this->data->ColumnAt(index).Metadata();
                names.emplace_back(name);
                const auto found = std::ranges::find(namesByColumn, std::wstring_view{ name });
                if (found == namesByColumn.end()) {
                    continue;
                }
                const auto column = static_cast<std::size_t>(found - namesByColumn.begin());
                for (std::size_t row = 0; row < result.size(); ++row) {
                    result[row][index] = rows.Get(row, column);
                }
            }
            this->SetData(std::make_shared<const Table_t>(Table_t::st_FromRows(std::move(names), std::move(result))));
        }

        framework::grid::geometry::GridArea Bounds() const {
            if (!this->data || this->gridGeometry.columns.size() != this->data->ColumnCount() ||
                this->gridGeometry.rows.size() != this->data->RowCount() + 1) {
                throw std::invalid_argument("Table data does not match geometry");
            }
            return this->gridGeometry.Bounds();
        }

    private:
        void Publish(Data_t data) {
            // Проверяем согласованность нового снимка до замены текущего.
            std::vector<std::wstring> captions;
            auto gridGeometry = this->arrangeFn(data, captions);
            if (!data || captions.size() != data->ColumnCount() ||
                gridGeometry.columns.size() != data->ColumnCount() || gridGeometry.rows.size() != data->RowCount() + 1) {
                throw std::invalid_argument("Table data does not match grid");
            }

            // Обновляем данные, заголовки и геометрию вместе.
            this->data = std::move(data);
            this->captions = std::move(captions);
            this->gridGeometry = std::move(gridGeometry);
        }

    private:
        ArrangeFn_t arrangeFn;

        Data_t data;
        std::vector<std::wstring> captions;
        framework::grid::geometry::GridGeometry gridGeometry;
    };
}