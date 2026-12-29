#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../../Framework/Grid/Geometry/GridGeometry.h"

#include <unordered_map>
#include <string_view>
#include <functional>
#include <stdexcept>
#include <utility>
#include <memory>
#include <string>
#include <vector>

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

        // Проецируем только объявленные колонки. Служебные ключи остаются в исходных строках.
        template<typename TRow, typename TKeyNameFn>
        void SetRows(const std::vector<TRow>& rows, TKeyNameFn keyNameFn) {
            std::vector<std::wstring> names;
            std::unordered_map<std::wstring_view, std::size_t> mapNameToIndex;
            for (std::size_t index = 0; index < this->data->ColumnCount(); ++index) {
                const auto& name = this->data->ColumnAt(index).Metadata();
                names.push_back(name);
                mapNameToIndex.emplace(name, index);
            }

            std::vector<Table_t::Row_t> result(rows.size(), Table_t::Row_t(names.size()));
            for (std::size_t row = 0; row < rows.size(); ++row) {
                for (const auto& [key, value] : rows[row]) {
                    const auto found = mapNameToIndex.find(keyNameFn(key));
                    if (found != mapNameToIndex.end()) {
                        result[row][found->second] = value;
                    }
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