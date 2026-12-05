#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    //
    // Api
    //
    grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateFormLayout() {
        return {
            .rowCount = 3,
            .columnCount = 18,
            .regions = {
                { .bounds = { .column = 0, .row = 0, .width = 2, .height = 1 } },
                { .bounds = { .column = 3, .row = 0, .width = 1, .height = 2 } },
                { .bounds = { .column = 1, .row = 2, .width = 3, .height = 1 } },
            },
        };
    }

    grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateCandidateLayout(
            unitoffice::excel::core::Table<std::wstring> table
        ) {
        if (table.ColumnCount() == 0) {
            return {};
        }
        const tables::TablePresentation tablePresentation{
            .columns = {
                { .index = 0, .units = 2 },
                { .index = 1, .units = 4 },
            },
            .rows = {
                { .index = 0, .units = 2 },
            },
        };
        tables::PresentedTable presentedTable(std::move(table), tablePresentation);
        grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> gridLayout{
            .rowCount = presentedTable.height,
            .columnCount = presentedTable.width,
        };
        gridLayout.regions.push_back({
            .bounds = {
                .column = 0,
                .row = 0,
                .width = presentedTable.width,
                .height = presentedTable.height,
            },
            .content = std::move(presentedTable),
            .presentation = {
                .showBackgroundGridLines = false,
            },
        });
        return gridLayout;
    }
}