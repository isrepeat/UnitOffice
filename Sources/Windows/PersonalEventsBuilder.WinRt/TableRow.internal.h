#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.candidates.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include "NativeTable.internal.h"

#include <utility>
#include <memory>
#include <vector>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct TableRow : winrt::implements<TableRow, WinRt::ITableRow, WinRt::candidates::ICandidateTableRow> {
        TableRow(std::shared_ptr<const NativeTable_t> table, std::size_t row)
            : table{ std::move(table) }
            , row{ row } {
        }

        //
        // ITableRow
        //
        auto Values() const {
            const auto rowView = this->table->RowAt(this->row);
            std::vector<winrt::hstring> values(rowView.begin(), rowView.end());
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

        //
        // ICandidateTableRow
        //
        auto Extensions() const {
            std::vector<Windows::Foundation::IInspectable> values;
            for (const auto& extension : this->table->rowExtensions.at(this->row)) {
                values.push_back(std::visit([](const auto& value) {
                    return winrt::box_value(TableRow::st_ToWinRt(value));
                }, extension));
            }
            return winrt::single_threaded_vector(std::move(values)).GetView();
        }

    private:
        static WinRt::candidates::CandidateDocument st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::CandidateDocument& value) {
            return {
                .Kind = winrt::hstring{ value.kind },
                .Number = winrt::hstring{ value.number },
                .Date = winrt::hstring{ value.date },
            };
        }

        static WinRt::candidates::ActingDuty st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::ActingDuty& value) {
            return {
                .Position = winrt::hstring{ value.position },
            };
        }

        static WinRt::candidates::ReportingPerson st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::ReportingPerson& value) {
            return {
                .Name = winrt::hstring{ value.name },
                .Rank = winrt::hstring{ value.rank },
            };
        }

        static WinRt::candidates::DeparturePlace st_ToWinRt(const ::unitoffice::personaleventsbuilder::core::DeparturePlace& value) {
            return {
                .Name = winrt::hstring{ value.name },
            };
        }

    private:
        std::shared_ptr<const NativeTable_t> table;
        std::size_t row;
    };
}