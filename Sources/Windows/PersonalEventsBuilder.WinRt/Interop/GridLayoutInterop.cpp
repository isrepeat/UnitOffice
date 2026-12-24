#include "GridLayoutInterop.p.h"

#include "../GridLayoutData.p.h"
#include "../ButtonContent.p.h"
#include "../FieldContent.p.h"
#include "../TableContent.p.h"
#include "../GridRegion.p.h"

#include <utility>
#include <variant>
#include <memory>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation::interop {
    WinRt::enums::RegionId ToWinRt(core::enums::RegionId regionId) {
        return static_cast<WinRt::enums::RegionId>(regionId);
    }

    namespace details {
        WinRt::RegionKey ToWinRtKey(const core::presentation::workspace::RegionKey& regionKey) {
            return {
                .GroupId = static_cast<WinRt::enums::GroupId>(regionKey.groupKey.groupId),
                .Id = interop::ToWinRt(regionKey.regionId),
                .Occurrence = regionKey.groupKey.occurrence,
            };
        }

        WinRt::GridArea ToWinRt(const core::presentation::grid::GridArea& gridArea) {
            return {
                .X = gridArea.x,
                .Y = gridArea.y,
                .Width = gridArea.width,
                .Height = gridArea.height,
            };
        }

        Windows::Foundation::IInspectable BoxRegionContent(std::shared_ptr<core::presentation::workspace::FieldContent>&& field) {
            return winrt::make<FieldContent>(std::move(field));
        }

        Windows::Foundation::IInspectable BoxRegionContent(const core::presentation::workspace::ButtonContent& buttonContent) {
            return winrt::make<ButtonContent>(interop::ToWinRt(buttonContent.id));
        }

        Windows::Foundation::IInspectable BoxRegionContent(core::presentation::workspace::TableContent&& tableContent) {
            return winrt::make<TableContent>(std::move(tableContent));
        }

        template<typename... TData>
        Windows::Foundation::IInspectable BoxRegionContent(std::variant<TData...>&& data) {
            return std::visit([](auto&& value) {
                return details::BoxRegionContent(std::move(value));
            }, std::move(data));
        }
    } // namespace details

    WinRt::IGridLayoutData ToWinRt(core::presentation::workspace::GridLayout_t gridLayoutData) {
        std::vector<Windows::Foundation::IReference<WinRt::RegionKey>> keys;
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.entries.size());
        for (auto& [region, key] : gridLayoutData.entries) {
            const auto gridArea = details::ToWinRt(region.bounds);
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
                .IsEnabled = region.presentation.isEnabled,
            };
            auto data = details::BoxRegionContent(std::move(region.content));
            keys.push_back(key ? Windows::Foundation::IReference<WinRt::RegionKey>(details::ToWinRtKey(*key)) : nullptr);
            regions.push_back(winrt::make<GridRegion>(
                gridArea,
                std::move(data),
                gridPresentationParams
            ));
        }
        return winrt::make<GridLayoutData>(
            details::ToWinRt(gridLayoutData.gridBounds),
            details::ToWinRt(gridLayoutData.contentBounds),
            std::move(regions),
            std::move(keys)
        );
    }
}