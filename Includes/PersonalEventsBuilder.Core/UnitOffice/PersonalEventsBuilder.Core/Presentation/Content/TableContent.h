#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include "../../Framework/Grid/Geometry/GridGeometry.h"
#include "../../Enums/RegionId.h"

#include <functional>
#include <stdexcept>
#include <optional>
#include <utility>
#include <memory>
#include <string>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::content {
    class TableContent final {
    public:
        using Table_t = excel::core::Table<std::wstring>;
        using Data_t = std::shared_ptr<const Table_t>;
        using ArrangeFn_t = std::function<framework::grid::geometry::GridGeometry(Data_t&, std::vector<std::wstring>&, std::optional<enums::RegionId>)>;

        explicit TableContent(ArrangeFn_t arrangeFn)
            : arrangeFn{ std::move(arrangeFn) } {
            this->Publish({}, std::nullopt);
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

        void SetData(Data_t data, std::optional<enums::RegionId> searchField = std::nullopt) {
            if (!data) {
                throw std::invalid_argument("Missing table data");
            }
            this->Publish(std::move(data), searchField);
        }

        framework::grid::geometry::GridArea Bounds() const {
            if (!this->data || this->gridGeometry.columns.size() != this->data->ColumnCount() ||
                this->gridGeometry.rows.size() != this->data->RowCount() + 1) {
                throw std::invalid_argument("Table data does not match geometry");
            }
            return this->gridGeometry.Bounds();
        }

    private:
        void Publish(Data_t data, std::optional<enums::RegionId> searchField) {
            // Проверяем согласованность нового снимка до замены текущего.
            std::vector<std::wstring> captions;
            auto gridGeometry = this->arrangeFn(data, captions, searchField);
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