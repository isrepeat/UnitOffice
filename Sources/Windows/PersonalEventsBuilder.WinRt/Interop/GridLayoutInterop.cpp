#include "GridLayoutInterop.p.h"

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h>

#include "../GridLayoutData.p.h"
#include "../PresentedTable.p.h"
#include "../GridRegion.p.h"

#include <utility>
#include <variant>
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

        static Windows::Foundation::IInspectable st_BoxRegionData(const core::presentation::forms::FormFieldData& formFieldData) {
            const WinRt::FormFieldData data{
                .Caption = winrt::hstring{ formFieldData.caption },
                .Placement = static_cast<WinRt::enums::Placement>(formFieldData.placement),
                .Value = winrt::hstring{ formFieldData.value },
                .IsReadOnly = formFieldData.isReadOnly,
            };
            return winrt::box_value(data);
        }

        static Windows::Foundation::IInspectable st_BoxRegionData(const core::presentation::forms::FormButtonData& formButtonData) {
            return winrt::box_value(WinRt::FormButtonData{ interop::st_ToWinRt(formButtonData.id) });
        }

        static Windows::Foundation::IInspectable st_BoxRegionData(std::monostate) {
            return nullptr;
        }

        static Windows::Foundation::IInspectable st_BoxRegionData(core::presentation::tables::PresentedTable&& presentedTable) {
            return winrt::make<PresentedTable>(std::move(presentedTable));
        }

        template<typename... TData>
        static Windows::Foundation::IInspectable st_BoxRegionData(std::variant<TData...>&& data) {
            return std::visit([](auto&& value) {
                return st_BoxRegionData(std::move(value));
            }, std::move(data));
        }
    } // namespace details

    template<typename TData>
    WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<TData, core::presentation::grid::RegionKey> gridLayoutData) {
        std::vector<Windows::Foundation::IReference<WinRt::RegionKey>> keys;
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.entries.size());
        for (auto& [region, key] : gridLayoutData.entries) {
            const auto gridArea = details::st_ToWinRt(region.bounds);
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
            };
            auto data = details::st_BoxRegionData(std::move(region.data));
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

    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::forms::FormLayout_t);
    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<std::variant<std::monostate, core::presentation::tables::PresentedTable>, core::presentation::grid::RegionKey>);
}