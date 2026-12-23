#include "WorkspacePresentation.p.h"

#include "../Form/FormBuilder.p.h"

#include <utility>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        GridLayout_t CreateCandidates() {
            // Тестовая таблица имеет собственный состав колонок во всех режимах.
            std::vector<excel::core::Table<std::wstring>::Row_t> rows;
            for (int index = 1; index <= 5; ++index) {
                rows.push_back({ L"", L"Кандидат " + std::to_wstring(index), L"", L"" });
            }
            const auto rowCount = rows.size();
            tables::TableContent tableContent{
                .data = std::make_shared<const excel::core::Table<std::wstring>>(excel::core::Table<std::wstring>::st_FromRows(
                    { L"Tr_Field_person_rank", L"Tr_Field_person_fullName", L"Tr_Field_person_taxId", L"Tr_Field_position_title" },
                    std::move(rows)
                )),
                .geometry = {
                    .columnWidths = { 2, 4, 2, 4 },
                    .rowHeights = std::vector<int>(rowCount, 6),
                    .headerHeight = 5,
                },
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
            .form = form::FormBuilder::st_CreateLayout(groups),
            .candidates = details::CreateCandidates(),
        };
        for (const auto group : groups) {
            if (group == enums::GroupId::FormExDocument) {
                form::FormBuilder::st_AppendDocument(workspaceLayout.form);
            }
        }
        return workspaceLayout;
    }
}