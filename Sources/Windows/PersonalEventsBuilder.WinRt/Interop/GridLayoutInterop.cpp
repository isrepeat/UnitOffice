#include "GridLayoutInterop.h"

#include "../GridLayoutData.h"
#include "../PresentedTable.h"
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
    WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<TContent> gridLayoutData) {
        const WinRt::GridSizeParams gridSizeParams{
            .Bounds = {
                .Column = gridLayoutData.bounds.column,
                .Row = gridLayoutData.bounds.row,
                .Width = gridLayoutData.bounds.width,
                .Height = gridLayoutData.bounds.height,
            },
            .CenterColumn = gridLayoutData.centerColumn,
            .CenterWidth = gridLayoutData.centerWidth,
        };
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.regions.size());
        for (auto& region : gridLayoutData.regions) {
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
        return winrt::make<GridLayoutData>(gridSizeParams, std::move(regions));
    }

    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<core::enums::FormFieldId>);
    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<std::variant<std::monostate, core::presentation::tables::PresentedTable>>);
}