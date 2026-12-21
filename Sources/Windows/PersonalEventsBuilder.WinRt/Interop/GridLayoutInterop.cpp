#include "GridLayoutInterop.p.h"

#include "../GridLayoutData.p.h"
#include "../TableContent.p.h"
#include "../GridRegion.p.h"
#include "../FormField.p.h"

#include <utility>
#include <variant>
#include <memory>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::enums::RegionId st_ToWinRt(core::enums::RegionId regionId) {
        return static_cast<WinRt::enums::RegionId>(regionId);
    }

    namespace details {
        WinRt::RegionKey ToWinRtKey(const core::presentation::grid::RegionKey& regionKey) {
            return {
                .Group = {
                    .Id = static_cast<WinRt::enums::GroupId>(regionKey.group.id),
                    .Occurrence = regionKey.group.occurrence,
                },
                .Id = interop::st_ToWinRt(regionKey.id),
            };
        }

        static WinRt::GridArea st_ToWinRt(const core::presentation::grid::GridArea& gridArea) {
            return {
                .X = gridArea.x,
                .Y = gridArea.y,
                .Width = gridArea.width,
                .Height = gridArea.height,
            };
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(std::shared_ptr<core::presentation::form::FormField>&& field) {
            return winrt::make<FormField>(std::move(field));
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(const core::presentation::form::FormButtonData& formButtonData) {
            return winrt::box_value(WinRt::FormButtonData{ interop::st_ToWinRt(formButtonData.id) });
        }

        static Windows::Foundation::IInspectable st_BoxRegionContent(core::presentation::tables::TableContent&& tableContent) {
            return winrt::make<TableContent>(std::move(tableContent));
        }

        template<typename... TData>
        static Windows::Foundation::IInspectable st_BoxRegionContent(std::variant<TData...>&& data) {
            return std::visit([](auto&& value) {
                return st_BoxRegionContent(std::move(value));
            }, std::move(data));
        }
    } // namespace details

    WinRt::IGridLayoutData st_ToWinRt(core::presentation::workspace::GridLayout_t gridLayoutData) {
        std::vector<Windows::Foundation::IReference<WinRt::RegionKey>> keys;
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.entries.size());
        for (auto& [region, key] : gridLayoutData.entries) {
            const auto gridArea = details::st_ToWinRt(region.bounds);
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
            };
            auto data = details::st_BoxRegionContent(std::move(region.content));
            keys.push_back(key ? Windows::Foundation::IReference<WinRt::RegionKey>(details::ToWinRtKey(*key)) : nullptr);
            regions.push_back(winrt::make<GridRegion>(
                gridArea,
                std::move(data),
                gridPresentationParams
            ));
        }
        return winrt::make<GridLayoutData>(
            details::st_ToWinRt(gridLayoutData.gridBounds),
            details::st_ToWinRt(gridLayoutData.contentBounds),
            std::move(regions),
            std::move(keys)
        );
    }
}