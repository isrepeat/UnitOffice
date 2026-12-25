#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/TableContent.h>

#include "Table.p.h"

#include <utility>
#include <vector>
#include <span>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct TableGeometry : winrt::implements<TableGeometry, WinRt::ITableGeometry> {
        explicit TableGeometry(::unitoffice::personaleventsbuilder::core::framework::grid::geometry::GridGeometry gridGeometry)
            : columns{ st_ToRanges(gridGeometry.columns) }
            , rows{ st_ToRanges(std::span{ gridGeometry.rows }.subspan(1)) }
            , headerHeight{ gridGeometry.rows.at(0).size } {
        }

        auto Columns() const {
            return this->columns;
        }

        auto Rows() const {
            return this->rows;
        }

        int HeaderHeight() const {
            return this->headerHeight;
        }

    private:
        using Ranges_t = Windows::Foundation::Collections::IVectorView<WinRt::GridRange>;

        static Ranges_t st_ToRanges(std::span<const ::unitoffice::personaleventsbuilder::core::framework::grid::geometry::GridRange> ranges) {
            std::vector<WinRt::GridRange> values;
            values.reserve(ranges.size());
            for (const auto& range : ranges) {
                values.push_back({ range.offset, range.size });
            }
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

        Ranges_t columns;
        Ranges_t rows;
        int headerHeight;
    };

    struct TableContent : winrt::implements<TableContent, WinRt::ITableContent> {
        explicit TableContent(::unitoffice::personaleventsbuilder::core::presentation::content::TableContent tableContent)
            : tableImpl{ winrt::make<Table>(std::move(tableContent.data), std::move(tableContent.captions)) }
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