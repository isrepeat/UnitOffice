#include "TableBuilder.p.h"

#include "../../Grid/GridLayout.p.h"

#include <stdexcept>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    GridLayout_t TableBuilder::st_CreateLayout(
        const TableLayoutSchema& schema,
        std::shared_ptr<const excel::core::Table<std::wstring>> data
    ) {
        if (!data) {
            throw std::invalid_argument("Table data is required");
        }
        TableContent tableContent{
            .data = data,
            .geometry = table::TableGeometry::st_Create(*data, schema.columns),
        };

        // Навигация и отображение используют одни и те же размеры региона.
        const auto bounds = tableContent.Bounds();
        GridLayout_t layout{};
        grid::GridLayout{ layout }.Add(GridLayout_t::Entry_t{
            .region = {
                .bounds = bounds,
                .content = std::move(tableContent),
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = schema.regionKey,
        });
        return layout;
    }
}