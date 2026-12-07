#include "GridLayoutInterop.internal.h"

#include "../GridLayoutData.internal.h"
#include "../PresentedTable.internal.h"
#include "../GridRegion.internal.h"

#include <utility>
#include <variant>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::enums::FormFieldId st_ToWinRt(core::enums::FormFieldId formFieldId) {
        return static_cast<WinRt::enums::FormFieldId>(formFieldId);
    }

    namespace details {
        static WinRt::GridArea st_ToWinRt(const core::presentation::grid::GridArea& gridArea) {
            return {
                .X = gridArea.x,
                .Y = gridArea.y,
                .Width = gridArea.width,
                .Height = gridArea.height,
            };
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(core::enums::FormFieldId formFieldId) {
            return winrt::box_value(interop::st_ToWinRt(formFieldId));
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
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.regions.size());
        for (auto& region : gridLayoutData.regions) {
            const auto gridArea = details::st_ToWinRt(region.bounds);
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
            };
            auto content = details::st_BoxRegionContent(std::move(region.content));
            regions.push_back(winrt::make<GridRegion>(gridArea, std::move(content), gridPresentationParams));
        }
        return winrt::make<GridLayoutData>(
            details::st_ToWinRt(gridLayoutData.gridBounds),
            details::st_ToWinRt(gridLayoutData.contentBounds),
            std::move(regions)
        );
    }

    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<core::enums::FormFieldId>);
    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<std::variant<std::monostate, core::presentation::tables::PresentedTable>>);
}