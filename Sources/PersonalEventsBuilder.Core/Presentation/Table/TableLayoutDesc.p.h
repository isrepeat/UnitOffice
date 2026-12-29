#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/TableContent.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/RegionCreationContext.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableRowLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableData.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Elements/GridPresentationParams.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <array>
#include <set>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    template<typename TLayout>
    struct TableLayoutDesc
        : framework::grid::elements::GridElement<TableLayoutDesc<TLayout>
        , framework::grid::elements::GridSizing::Dynamic> {
        enums::RegionId regionId;
        TLayout layout;

        constexpr framework::grid::elements::GridPresentationParams crtp_DefaultPresentation() const {
            return {
                .showBackgroundGridLines = false,
            };
        }

        constexpr TableLayoutDesc(enums::RegionId regionId, TLayout layout)
            : regionId{ regionId }
            , layout{ layout } {
        }

        content::TableContent CreateContent(const layout::RegionCreationContext& regionCreationContext) const {
            const auto resolved = this->layout.Resolve(regionCreationContext);
            return TableLayoutDesc<decltype(resolved)>{ this->regionId, resolved }.CreateContent();
        }

        content::TableContent CreateContent() const {
            // Шаблон фиксированной оси известен до загрузки данных.
            const std::array empty{ TableData::columns.Count(0), TableData::rows.Count(0) };
            std::vector<TableColumnLayoutDesc> columns;
            this->layout.columns.VisitTracks(empty, [&](const auto& column, auto) {
                columns.push_back(column);
            });
            if (!columns.empty()) {
                return content::TableContent{ [grid = this->layout, columns](
                    content::TableContent::Data_t& data,
                    std::vector<std::wstring>& captions
                ) {
                    data = TableLayoutDesc::st_CreateTable(data, columns, captions);
                    return grid.Create(TableData::columns.Count(0), TableData::rows.Count(data->RowCount()));
                } };
            }

            // Для таблицы с динамической осью состав и порядок задаёт сам результат запроса.
            return content::TableContent{ [grid = this->layout](content::TableContent::Data_t& data, std::vector<std::wstring>& captions) {
                if (!data) {
                    data = std::make_shared<const Table_t>(Table_t::st_FromRows({}, {}));
                }
                std::vector<std::wstring_view> keys;
                for (std::size_t index = 0; index < data->ColumnCount(); ++index) {
                    keys.emplace_back(data->ColumnAt(index).Metadata());
                }
                const std::array inputs{ TableData::columns.Keys(keys), TableData::rows.Count(data->RowCount()) };
                return grid.ArrangeColumns(inputs, [&](const TableColumnLayoutDesc& column) {
                    const auto key = keys.at(captions.size());
                    captions.emplace_back(column.caption ? std::wstring_view{ column.caption } : key);
                });
            } };
        }

    private:
        using Table_t = content::TableContent::Table_t;

        static content::TableContent::Data_t st_CreateTable(
            const content::TableContent::Data_t& source,
            const std::vector<TableColumnLayoutDesc>& columns,
            std::vector<std::wstring>& captions
        ) {
            // Сначала резервируем все явные имена, включая объявленные после безымянных колонок.
            std::set<std::wstring> reserved;
            std::vector<std::wstring> names;
            std::vector<std::optional<Table_t::ColumnView_t>> values;
            for (const auto& column : columns) {
                const auto& input = column.source;
                auto& name = names.emplace_back(input.ResultName());
                auto& view = values.emplace_back();
                if (source && (input.index || !input.name.empty())) {
                    try {
                        view = source->ColumnAt(input);
                    } catch (const std::out_of_range&) {
                        throw std::invalid_argument("Missing source column");
                    }
                    if (name.empty()) {
                        name = view->Metadata();
                    }
                }
                if (!name.empty() && !reserved.insert(name).second) {
                    throw std::invalid_argument("Duplicate result column");
                }
            }

            // Техническое имя не заменяет пустую подпись в интерфейсе.
            std::size_t number = 1;
            for (std::size_t i = 0; i < columns.size(); ++i) {
                if (names[i].empty()) {
                    do {
                        names[i] = L"Column" + std::to_wstring(number++);
                    } while (!reserved.insert(names[i]).second);
                }
                const auto& column = columns[i];
                captions.emplace_back(column.caption ? std::wstring_view{ column.caption } : std::wstring_view{ names[i] });
            }

            // Готовая проекция уже содержит столбцы в порядке композиции.
            if (source && source->ColumnCount() == columns.size()) {
                bool ordered = true;
                for (std::size_t index = 0; index < columns.size(); ++index) {
                    const auto& input = columns[index].source;
                    if (input.index || input.name != names[index] || source->ColumnAt(index).Metadata() != names[index]) {
                        ordered = false;
                        break;
                    }
                }
                if (ordered) {
                    return source;
                }
            }

            // Колонки без источника получают собственные пустые ячейки.
            std::vector<Table_t::Row_t> rows(source ? source->RowCount() : 0, Table_t::Row_t(columns.size()));
            for (std::size_t i = 0; i < values.size(); ++i) {
                if (values[i]) {
                    for (std::size_t row = 0; row < rows.size(); ++row) {
                        rows[row][i] = (*values[i])[row];
                    }
                }
            }
            return std::make_shared<const Table_t>(Table_t::st_FromRows(std::move(names), std::move(rows)));
        }
    };
}