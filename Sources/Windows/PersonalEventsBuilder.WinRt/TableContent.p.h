#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/TableContent.h>

#include "Table.p.h"

#include <utility>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct TableGeometry : winrt::implements<TableGeometry, WinRt::ITableGeometry> {
        explicit TableGeometry(::unitoffice::personaleventsbuilder::core::presentation::workspace::TableGeometry tableGeometry)
            : columnWidths{ winrt::single_threaded_vector(std::move(tableGeometry.columnWidths)).GetView() }
            , rowHeights{ winrt::single_threaded_vector(std::move(tableGeometry.rowHeights)).GetView() }
            , headerHeight{ tableGeometry.headerHeight } {
        }

        auto ColumnWidths() const {
            return this->columnWidths;
        }

        auto RowHeights() const {
            return this->rowHeights;
        }

        int HeaderHeight() const {
            return this->headerHeight;
        }

    private:
        winrt::Windows::Foundation::Collections::IVectorView<int> columnWidths;
        winrt::Windows::Foundation::Collections::IVectorView<int> rowHeights;
        int headerHeight;
    };

    struct TableContent : winrt::implements<TableContent, WinRt::ITableContent> {
        explicit TableContent(::unitoffice::personaleventsbuilder::core::presentation::workspace::TableContent tableContent)
            : tableImpl{ winrt::make<Table>(std::move(tableContent.data)) }
            , tableGeometryImpl{ winrt::make<TableGeometry>(std::move(tableContent.geometry)) } {
        }

        WinRt::ITable Data() const {
            return this->tableImpl;
        }

        WinRt::ITableGeometry Geometry() const {
            return this->tableGeometryImpl;
        }

    private:
        WinRt::ITable tableImpl;
        WinRt::ITableGeometry tableGeometryImpl;
    };
}