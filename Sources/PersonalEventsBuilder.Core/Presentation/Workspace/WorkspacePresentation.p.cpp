#include "WorkspacePresentation.p.h"

#include "CandidateColumns.p.h"
#include "FormBuilder.p.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        GridLayout_t CreateCandidates() {
            // Тестовая таблица имеет собственный состав колонок во всех режимах.
            std::vector<std::wstring> titles;
            for (const auto& column : candidateColumns) {
                titles.emplace_back(column.caption);
            }
            std::vector<excel::core::Table<std::wstring>::Row_t> rows;
            for (int index = 1; index <= 5; ++index) {
                auto& row = rows.emplace_back();
                for (const auto& column : candidateColumns) {
                    row.emplace_back(column.source == definitions::Personnel::Source::Columns::fullName ? L"Кандидат " + std::to_wstring(index) : L"");
                }
            }
            const auto table = std::make_shared<const excel::core::Table<std::wstring>>(
                excel::core::Table<std::wstring>::st_FromRows(std::move(titles), std::move(rows))
            );
            TableContent tableContent{
                .data = table,
                .geometry = TableGeometry::st_Create(*table),
            };

            // Навигация и отображение используют одни и те же размеры региона.
            const auto bounds = tableContent.Bounds();
            GridLayout_t layout{ .gridBounds = bounds, .contentBounds = bounds };
            layout.entries.push_back({
                .region = {
                    .bounds = bounds,
                    .content = std::move(tableContent),
                    .presentation = { .showBackgroundGridLines = false },
                },
                .key = grid::RegionKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable },
            });
            return layout;
        }
    } // namespace details

    WorkspaceLayout WorkspacePresentation::st_Create(std::span<const enums::GroupId> groups) {
        WorkspaceLayout workspaceLayout{
            .form = FormBuilder::st_CreateLayout(groups),
            .candidates = details::CreateCandidates(),
        };
        for (const auto group : groups) {
            if (group == enums::GroupId::FormExDocument) {
                FormBuilder::st_AppendDocument(workspaceLayout.form);
            }
        }
        return workspaceLayout;
    }
}