#include "WorkspaceBuilder.p.h"

#include "../Composition/CandidatesTableComposition.p.h"
#include "../Composition/FormComposition.p.h"

#include "TableBuilder.p.h"
#include "FormBuilder.p.h"

#include <utility>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    std::shared_ptr<const excel::core::Table<std::wstring>> WorkspaceBuilder::st_CreateSampleCandidates() {
        // Заголовки, значения и геометрия используют один порядок колонок.
        constexpr const auto& columns = CandidatesTableComposition::schema.columns;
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
        return std::make_shared<const excel::core::Table<std::wstring>>(
            excel::core::Table<std::wstring>::st_FromRows(std::move(titles), std::move(rows))
        );
    }

    WorkspaceLayout WorkspaceBuilder::st_CreateLayout(std::span<const enums::GroupId> groupIds) {
        return WorkspaceLayout{
            .formLayout = FormBuilder::st_CreateLayout(FormComposition::schema, groupIds),
            .candidatesTableLayout = TableBuilder::st_CreateLayout(CandidatesTableComposition::schema, st_CreateSampleCandidates()),
        };
    }

    void WorkspaceBuilder::st_AppendDocument(WorkspaceLayout& workspaceLayout) {
        FormBuilder::st_AppendAnchoredGroup(FormComposition::schema, workspaceLayout.formLayout, enums::GroupId::FormExDocument);
    }
}