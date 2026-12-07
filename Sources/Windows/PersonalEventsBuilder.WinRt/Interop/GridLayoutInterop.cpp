#include "GridLayoutInterop.internal.h"

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h>
#include <UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateRegionId.h>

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
        Windows::Foundation::IInspectable BoxRegionKey(const core::presentation::forms::FormFieldKey& formFieldKey) {
            return winrt::box_value(WinRt::FormFieldKey{
                .FormGroupKey = {
                    .FormGroupId = static_cast<WinRt::enums::FormGroupId>(formFieldKey.formGroupKey.formGroupId),
                    .Occurrence = formFieldKey.formGroupKey.occurrence,
                },
                .FormFieldId = interop::st_ToWinRt(formFieldKey.formFieldId),
            });
        }

        Windows::Foundation::IInspectable BoxRegionKey(core::enums::CandidateRegionId candidateRegionId) {
            return winrt::box_value(static_cast<WinRt::enums::CandidateRegionId>(candidateRegionId));
        }

        static WinRt::GridArea st_ToWinRt(const core::presentation::grid::GridArea& gridArea) {
            return {
                .X = gridArea.x,
                .Y = gridArea.y,
                .Width = gridArea.width,
                .Height = gridArea.height,
            };
        }

        static Windows::Foundation::IInspectable st_BoxRegionData(core::enums::FormFieldId formFieldId) {
            return winrt::box_value(interop::st_ToWinRt(formFieldId));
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

    template<typename TData, typename TKey>
    WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<TData, TKey> gridLayoutData) {
        std::vector<WinRt::IGridRegion> regions;
        regions.reserve(gridLayoutData.regions.size());
        for (auto& region : gridLayoutData.regions) {
            const auto gridArea = details::st_ToWinRt(region.bounds);
            const WinRt::GridPresentationParams gridPresentationParams{
                .ShowBackgroundGridLines = region.presentation.showBackgroundGridLines,
            };
            auto data = details::st_BoxRegionData(std::move(region.data));
            regions.push_back(winrt::make<GridRegion>(
                gridArea,
                region.key ? details::BoxRegionKey(*region.key) : nullptr,
                std::move(data),
                gridPresentationParams
            ));
        }
        return winrt::make<GridLayoutData>(
            details::st_ToWinRt(gridLayoutData.gridBounds),
            details::st_ToWinRt(gridLayoutData.contentBounds),
            std::move(regions)
        );
    }

    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<core::enums::FormFieldId, core::presentation::forms::FormFieldKey>);
    template WinRt::IGridLayoutData st_ToWinRt(core::presentation::grid::GridLayoutData<std::variant<std::monostate, core::presentation::tables::PresentedTable>, core::enums::CandidateRegionId>);
}