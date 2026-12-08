#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Tables/PresentedTable.h>

#include "Table.internal.h"

#include <utility>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct PresentedTable : winrt::implements<PresentedTable, WinRt::IPresentedTable, WinRt::ILookupScope> {
        explicit PresentedTable(::unitoffice::personaleventsbuilder::core::presentation::tables::PresentedTable presentedTable)
            : presentedColumns{ std::move(presentedTable) }
            , tableImpl{ winrt::make<Table>(std::move(presentedTable.table)) }
            , columnWidths{ winrt::single_threaded_vector(std::move(presentedTable.columnWidths)).GetView() }
            , rowHeights{ winrt::single_threaded_vector(std::move(presentedTable.rowHeights)).GetView() } {
        }

        Windows::Foundation::IInspectable Find(const Windows::Foundation::IInspectable& key) const {
            const auto field = key.try_as<Windows::Foundation::IReference<WinRt::enums::RegionId>>();
            if (field) {
                const auto* column = this->presentedColumns.Find(static_cast<::unitoffice::personaleventsbuilder::core::enums::RegionId>(field.Value()));
                if (column) {
                    return winrt::box_value(WinRt::PresentedColumn{ column->index, column->start, column->width });
                }
            }
            return nullptr;
        }

        WinRt::ITable Data() const {
            return this->tableImpl;
        }

        auto ColumnWidthsInGridUnits() const {
            return this->columnWidths;
        }

        auto RowHeightsInGridUnits() const {
            return this->rowHeights;
        }

    private:
        ::unitoffice::personaleventsbuilder::core::presentation::tables::PresentedColumns presentedColumns;
        WinRt::ITable tableImpl;
        winrt::Windows::Foundation::Collections::IVectorView<int> columnWidths;
        winrt::Windows::Foundation::Collections::IVectorView<int> rowHeights;
    };
}