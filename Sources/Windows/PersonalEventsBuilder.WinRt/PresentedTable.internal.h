#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Tables/PresentedTable.h>

#include "Table.internal.h"

#include <utility>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct PresentedTable : winrt::implements<PresentedTable, WinRt::IPresentedTable> {
        explicit PresentedTable(::unitoffice::personaleventsbuilder::core::presentation::tables::PresentedTable presentedTable)
            : tableImpl{ winrt::make<Table>(std::move(presentedTable.table)) }
            , columnWidths{ winrt::single_threaded_vector(std::move(presentedTable.columnWidths)).GetView() }
            , rowHeights{ winrt::single_threaded_vector(std::move(presentedTable.rowHeights)).GetView() } {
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
        WinRt::ITable tableImpl;
        winrt::Windows::Foundation::Collections::IVectorView<int> columnWidths;
        winrt::Windows::Foundation::Collections::IVectorView<int> rowHeights;
    };
}