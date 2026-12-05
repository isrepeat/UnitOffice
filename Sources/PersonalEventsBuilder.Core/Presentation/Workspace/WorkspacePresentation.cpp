#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        constexpr int nameWidth = 2;
        constexpr int rankWidth = 4;
    } // namespace details

    //
    // Api
    //
    grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateFormLayout(bool showRightGroup) {
        constexpr int primaryWidth = details::nameWidth + details::rankWidth;
        grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> layout{
            .rowCount = 3,
            .columnCount = primaryWidth,
            .centerColumn = 0,
            .centerWidth = primaryWidth,
            .regions = {
                { .bounds = { .column = 0, .row = 0, .width = details::nameWidth, .height = 1 } },
                { .bounds = { .column = details::nameWidth, .row = 0, .width = details::rankWidth, .height = 2 } },
                { .bounds = { .column = 1, .row = 2, .width = 3, .height = 1 } },
            },
        };
        if (showRightGroup) {
            constexpr int extensionWidth = 2;
            layout.regions.push_back({
                .bounds = {
                    .column = primaryWidth,
                    .row = 0,
                    .width = extensionWidth,
                    .height = 1,
                },
            });
            layout.columnCount += extensionWidth;
        }
        return layout;
    }

    grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateCandidateLayout(
            unitoffice::excel::core::Table<std::wstring> table
        ) {
        if (table.ColumnCount() == 0) {
            return {};
        }
        const tables::TablePresentation tablePresentation{
            .columns = {
                { .index = 0, .units = details::nameWidth },
                { .index = 1, .units = details::rankWidth },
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