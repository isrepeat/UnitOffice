#pragma once
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/PersonalEventsBuilder.WinRt.h>

#include <UnitOffice/PersonalEventsBuilder.Core/CandidateTable.h>

namespace winrt::PersonalEventsBuilder::WinRt::implementation {
    struct CandidateCell : winrt::implements<CandidateCell, WinRt::ICandidateCell> {
        explicit CandidateCell(const std::wstring& text)
            : text{ text } {
        }

        winrt::hstring Text() const {
            return this->text;
        }

        static WinRt::ICandidateCell st_Project(const unitoffice::excel::core::Table::Row& row, const std::optional<size_t>& sourceIndex) {
            return sourceIndex ? winrt::make<CandidateCell>(row.cells.at(*sourceIndex)) : nullptr;
        }

    private:
        winrt::hstring text;
    };

    struct CandidateColumn : winrt::implements<CandidateColumn, WinRt::ICandidateColumn> {
        CandidateColumn(
            const unitoffice::personaleventsbuilder::core::model::CandidateColumn& candidateColumn,
            const unitoffice::personaleventsbuilder::core::CandidateTable& candidateTable
        )
            : span{ candidateColumn.span }
            , start{ candidateColumn.start }
            , formFieldId{ candidateColumn.fieldId }
            , header{ CandidateCell::st_Project(candidateTable.View().Header(), candidateColumn.sourceIndex) } {
            if (candidateColumn.sourceIndex) {
                this->columnId = candidateTable.Column(*candidateColumn.sourceIndex).columnId;
            }
        }

        int Start() const {
            return this->start;
        }
        int Span() const {
            return this->span;
        }
        winrt::hstring ColumnId() const {
            return this->columnId;
        }
        winrt::hstring FormFieldId() const {
            return this->formFieldId;
        }
        WinRt::ICandidateCell Header() const {
            return this->header;
        }

    private:
        int span;
        int start;
        winrt::hstring columnId;
        winrt::hstring formFieldId;
        WinRt::ICandidateCell header;
    };

    struct CandidateRow : winrt::implements<CandidateRow, WinRt::ICandidateRow> {
        CandidateRow(
            const unitoffice::excel::core::Table::Row& row,
            const std::vector<unitoffice::personaleventsbuilder::core::model::CandidateColumn>& candidateColumns
        ) {
            this->candidateCells.reserve(candidateColumns.size());
            for (const auto& candidateColumn : candidateColumns) {
                this->candidateCells.push_back(CandidateCell::st_Project(row, candidateColumn.sourceIndex));
            }
        }

        WinRt::ICandidateCell GetCellAt(uint32_t column) const {
            return this->candidateCells.at(column);
        }

    private:
        std::vector<WinRt::ICandidateCell> candidateCells;
    };

    struct CandidateTable : winrt::implements<CandidateTable, WinRt::ICandidateTable> {
        CandidateTable(
            const unitoffice::personaleventsbuilder::core::CandidateTable& candidateTable,
            const std::vector<unitoffice::personaleventsbuilder::core::model::CandidateColumn>& candidateColumns
        ) {
            std::vector<WinRt::ICandidateColumn> projectedCandidateColumns;
            for (const auto& candidateColumn : candidateColumns) {
                projectedCandidateColumns.push_back(winrt::make<CandidateColumn>(candidateColumn, candidateTable));
            }
            this->candidateColumns = winrt::single_threaded_vector(std::move(projectedCandidateColumns)).GetView();

            std::vector<WinRt::ICandidateRow> projectedCandidateRows;
            for (const auto& row : candidateTable.View().Body()) {
                projectedCandidateRows.push_back(winrt::make<CandidateRow>(row, candidateColumns));
            }
            this->candidateRows = winrt::single_threaded_vector(std::move(projectedCandidateRows)).GetView();
        }

        auto Columns() const {
            return this->candidateColumns;
        }
        auto Rows() const {
            return this->candidateRows;
        }

    private:
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::ICandidateRow> candidateRows{nullptr};
        winrt::Windows::Foundation::Collections::IVectorView<WinRt::ICandidateColumn> candidateColumns{nullptr};
    };
}