#include "GridLayoutInterop.h"

#include "../PresentedTable.h"
#include "../GridLayout.h"
#include "../GridRegion.h"

#include <utility>
#include <variant>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::enums::FormFieldId st_ToWinRt(core::enums::FormFieldId formFieldId) {
        return static_cast<WinRt::enums::FormFieldId>(formFieldId);
    }

    namespace details {
        static Windows::Foundation::IInspectable st_BoxRegionContent(core::enums::FormFieldId formFieldId) {
            return winrt::box_value(st_ToWinRt(formFieldId));
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(std::monostate) {
            return nullptr;
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(core::presentation::tables::PresentedTable&& presentedTable) {
            return winrt::make<PresentedTable>(std::move(presentedTable));
        }

        template<typename... TContent>
        static Windows::Foundation::IInspectable st_BoxRegionContent(std::variant<TContent...>&& content) {
            return std::visit([](auto&& value) {
                return st_BoxRegionContent(std::move(value));
            }, std::move(content));
        }
    } // namespace details

    template<typename TContent>
    WinRt::IGridLayout st_ToWinRt(core::presentation::grid::GridLayout<TContent> gridLayout) {
        const WinRt::GridSizeParams gridSizeParams{
            .RowCount = gridLayout.rowCount,
            .ColumnCount = gridLayout.columnCount,
            .CenterColumn = gridLayout.centerColumn,
            .CenterWidth = gridLayout.centerWidth,
        };
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayout.regions.size());
        for (auto& region : gridLayout.regions) {
            const WinRt::GridArea gridArea{
                .Column = region.bounds.column,
                .Row = region.bounds.row,
                .Width = region.bounds.width,
                .Height = region.bounds.height,
            };
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
            };
            auto content = details::st_BoxRegionContent(std::move(region.content));
            regions.push_back(winrt::make<GridRegion>(gridArea, std::move(content), gridPresentationParams));
        }
        return winrt::make<GridLayout>(gridSizeParams, std::move(regions));
    }

    template WinRt::IGridLayout st_ToWinRt(core::presentation::grid::GridLayout<core::enums::FormFieldId>);
    template WinRt::IGridLayout st_ToWinRt(core::presentation::grid::GridLayout<std::variant<std::monostate, core::presentation::tables::PresentedTable>>);
}