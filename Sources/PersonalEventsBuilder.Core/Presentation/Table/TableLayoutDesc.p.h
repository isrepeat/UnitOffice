#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/TableContent.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableRowLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableData.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/RegionId.h"

#include <string_view>
#include <stdexcept>
#include <utility>
#include <vector>
#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    template<typename TLayout>
    struct TableLayoutDesc : framework::grid::elements::GridElement<TableLayoutDesc<TLayout>, framework::grid::elements::GridSizing::Dynamic> {
        enums::RegionId regionId;
        TLayout layout;

        constexpr TableLayoutDesc(enums::RegionId regionId, TLayout layout)
            : regionId{ regionId }
            , layout{ layout } {
        }

        content::TableContent CreateContent() const {
            using Table_t = content::TableContent::Table_t;

            // До загрузки строк доступны только статические колонки.
            const std::array empty{ TableData::columns.Count(0), TableData::rows.Count(0) };
            std::vector<std::wstring> names;
            this->layout.columns.VisitTracks(empty, [&](const TableColumnLayoutDesc& column, auto) {
                names.emplace_back(column.source.ResultName());
            });

            // Экземпляр хранит собственную копию композиции для следующих загрузок.
            const auto arrange = [grid = this->layout](const Table_t& data, std::vector<std::wstring>& captions) {
                std::vector<std::wstring_view> keys;
                keys.reserve(data.ColumnCount());
                for (std::size_t index = 0; index < data.ColumnCount(); ++index) {
                    keys.emplace_back(data.ColumnAt(index).Metadata());
                }
                const std::array inputs{ TableData::columns.Keys(keys), TableData::rows.Count(data.RowCount()) };
                const auto addCaption = [&](const TableColumnLayoutDesc& column) {
                    if (captions.size() >= keys.size()) {
                        throw std::invalid_argument("Missing table column");
                    }
                    if (column.caption) {
                        captions.emplace_back(column.caption);
                    } else {
                        captions.emplace_back(keys.at(captions.size()));
                    }
                };
                return grid.ArrangeColumns(inputs, addCaption);
            };
            return content::TableContent{ Table_t::st_FromRows(std::move(names), {}), arrange };
        }
    };
}