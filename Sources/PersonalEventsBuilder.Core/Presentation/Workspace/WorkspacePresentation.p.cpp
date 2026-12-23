#include "WorkspacePresentation.p.h"

#include "../Grid/GridLayout.p.h"

#include "TableComposition.p.h"
#include "FormBuilder.p.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        GridLayout_t CreateCandidates() {
            // Заголовки, значения и геометрия используют один порядок колонок.
            constexpr const auto& columns = TableComposition::columns.regions;
            std::vector<std::wstring> titles;
            for (const auto& column : columns) {
                titles.emplace_back(column.content->caption);
            }
            std::vector<excel::core::Table<std::wstring>::Row_t> rows;
            for (int index = 1; index <= 5; ++index) {
                auto& row = rows.emplace_back();
                for (const auto& column : columns) {
                    row.emplace_back(column.content->source == definitions::Personnel::Source::Columns::fullName ? L"Кандидат " + std::to_wstring(index) : L"");
                }
            }
            const auto table = std::make_shared<const excel::core::Table<std::wstring>>(
                excel::core::Table<std::wstring>::st_FromRows(std::move(titles), std::move(rows))
            );
            TableContent tableContent{
                .data = table,
                .geometry = TableGeometry::st_Create(*table, columns),
            };

            // Навигация и отображение используют одни и те же размеры региона.
            const auto bounds = tableContent.Bounds();
            GridLayout_t layout{};
            grid::GridLayout{ layout }.Add(GridLayout_t::Entry{
                .region = {
                    .bounds = bounds,
                    .content = std::move(tableContent),
                    .presentation = { .showBackgroundGridLines = false },
                },
                .key = RegionKey{ enums::GroupId::Candidates, enums::RegionId::CandidatesTable },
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