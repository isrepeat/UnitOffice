#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include <algorithm>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        constexpr int nameWidth = 2;
        constexpr int rankWidth = 4;

        struct FormComposition {
            std::span<const grid::GridArea> primary;
            std::span<const grid::GridArea> right;

            grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> CreateLayout() const {
                grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> layout{};
                // Основная группа задаёт диапазон центрирования до добавления боковых полей.
                FormComposition::st_AppendGroup(layout, this->primary);
                layout.centerWidth = layout.columnCount;

                // Правая группа начинается сразу за основной и расширяет только границы формы.
                FormComposition::st_AppendGroup(layout, this->right);
                return layout;
            }

        private:
            static void st_AppendGroup(
                grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>>& layout,
                std::span<const grid::GridArea> fields
            ) {
                const int startColumn = layout.columnCount;
                for (auto bounds : fields) {
                    bounds.column += startColumn;
                    layout.regions.push_back({
                        .bounds = bounds,
                    });
                    layout.columnCount = std::max(layout.columnCount, bounds.column + bounds.width);
                    layout.rowCount = std::max(layout.rowCount, bounds.row + bounds.height);
                }
            }
        };
    } // namespace details

    //
    // Api
    //
    grid::GridLayout<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateFormLayout(bool showRightGroup) {
        constexpr grid::GridArea primary[] = {
            { .column = 0, .row = 0, .width = details::nameWidth, .height = 1 },
            { .column = details::nameWidth, .row = 0, .width = details::rankWidth, .height = 2 },
            { .column = 1, .row = 2, .width = 3, .height = 1 },
        };
        constexpr grid::GridArea right[] = {
            { .column = 0, .row = 0, .width = 2, .height = 1 },
        };
        const details::FormComposition formComposition{
            .primary = primary,
            .right = showRightGroup ? std::span<const grid::GridArea>(right) : std::span<const grid::GridArea>{},
        };
        return formComposition.CreateLayout();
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