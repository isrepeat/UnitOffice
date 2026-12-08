#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "FormDescription.internal.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        struct CandidateFieldRule {
            enums::GroupId group;
            enums::RegionId source;
            enums::RegionId column;
            const wchar_t* prefix;
        };

        void AppendCandidateExtension(
            std::vector<unitoffice::excel::core::Table<std::wstring>::Row_t>& rows,
            std::size_t firstDetail,
            std::size_t columnCount,
            const std::map<enums::RegionId, int>& columnIndices,
            const tables::CandidateExtension& candidateExtension
        ) {
            constexpr CandidateFieldRule rules[] = {
                { enums::GroupId::FormDocument, enums::RegionId::FieldDocumentKind, enums::RegionId::FieldDocumentType, L"" },
                { enums::GroupId::FormDocument, enums::RegionId::FieldDocumentNumber, enums::RegionId::FieldDocumentType, L"№ " },
                { enums::GroupId::FormDocument, enums::RegionId::FieldDocumentDate, enums::RegionId::FieldDocumentType, L"" },
            };

            // Собираем значения одного экземпляра группы по колонкам таблицы.
            std::map<int, std::wstring> cells;
            for (const auto& rule : rules) {
                if (rule.group != candidateExtension.group) {
                    continue;
                }
                const auto value = candidateExtension.values.find(rule.source);
                if (value == candidateExtension.values.end() || value->second.empty()) {
                    continue;
                }
                auto& cell = cells[columnIndices.at(rule.column)];
                if (!cell.empty()) {
                    cell += L" · ";
                }
                cell += rule.prefix;
                cell += value->second;
            }
            if (cells.empty()) {
                return;
            }

            // Занимаем первую подстроку кандидата, в которой помещается вся группа.
            auto row = std::find_if(rows.begin() + firstDetail, rows.end(), [&](const auto& detail) {
                return std::ranges::all_of(cells, [&](const auto& cell) { return detail[cell.first].empty(); });
            });
            auto& detail = row == rows.end() ? rows.emplace_back(columnCount) : *row;
            for (auto& [column, value] : cells) {
                detail[column] = std::move(value);
            }
        }

        struct FormComposition {
            grid::GridArea gridBounds;
            std::span<const form::Field> primary;
            std::span<const form::Extension> extensions;

            forms::FormLayout_t CreateLayout(std::span<const enums::GroupId> groups) const {
                forms::FormLayout_t layout{};
                // Сначала формируем верхний ряд. Координаты во всех группах локальные.
                this->AppendExtensions(layout, groups, enums::Placement::Left);
                // Переносим левые группы в отрицательные столбцы, сохраняя их порядок.
                layout.contentBounds.x = -layout.contentBounds.width;
                for (auto& [region, key] : layout.entries) {
                    region.bounds.x += layout.contentBounds.x;
                }
                FormComposition::st_AppendGroup(layout, this->primary, { enums::GroupId::Form }, 0, 0);
                this->AppendExtensions(layout, groups, enums::Placement::Right);

                // Привязанные группы размещаем после полей, на которые они ссылаются.
                this->AppendExtensions(layout, groups, enums::Placement::Below);

                // Все режимы формы занимают полную ширину сетки, а высоту задают размещённые поля.
                layout.gridBounds = this->gridBounds;
                int left = layout.gridBounds.x;
                int right = left + layout.gridBounds.width;
                for (const auto& [region, key] : layout.entries) {
                    left = std::min(left, region.bounds.x);
                    right = std::max(right, region.bounds.x + region.bounds.width);
                }
                layout.gridBounds.x = left;
                layout.gridBounds.width = right - left;
                layout.gridBounds.height = std::max(layout.gridBounds.height, layout.contentBounds.height);
                layout.contentBounds.x = left;
                layout.contentBounds.width = right - left;
                return layout;
            }

        private:
            void AppendExtensions(
                forms::FormLayout_t& layout,
                std::span<const enums::GroupId> groups,
                enums::Placement placement
            ) const {
                std::map<enums::GroupId, std::uint64_t> occurrences;
                for (const auto id : groups) {
                    const auto& extension = this->FindExtension(id);
                    if (extension.placement == placement) {
                        const bool below = placement == enums::Placement::Below;
                        int column = layout.contentBounds.x + layout.contentBounds.width;
                        int row = 0;
                        if (below) {
                            const auto* anchor = grid::FindPath<forms::FormLayout_t::Region_t>(layout, extension.anchor.value());
                            if (!anchor) {
                                throw std::logic_error("Missing form anchor");
                            }
                            column = anchor->bounds.x;
                            row = FormComposition::st_FindFreeRow(layout, extension, anchor->bounds);
                        }
                        FormComposition::st_AppendGroup(
                            layout,
                            extension.fields,
                            { id, occurrences[id]++ },
                            column,
                            row
                        );
                    }
                }
            }

            const form::Extension& FindExtension(enums::GroupId id) const {
                const auto found = std::ranges::find(this->extensions, id, &form::Extension::groupId);
                if (found == this->extensions.end()) {
                    throw std::invalid_argument("Unknown form group");
                }
                return *found;
            }

            static int st_FindFreeRow(const forms::FormLayout_t& layout, const form::Extension& extension, const grid::GridArea& anchor) {
                // Проверяем занятые ячейки каждого поля, начиная сразу под якорем.
                for (int row = anchor.y + anchor.height; ; ++row) {
                    const bool occupied = std::ranges::any_of(extension.fields, [&](const form::Field& field) {
                        const int left = anchor.x + field.column;
                        return std::ranges::any_of(layout.entries, [&](const auto& entry) {
                            const auto& bounds = entry.region.bounds;
                            return bounds.y == row && left < bounds.x + bounds.width && bounds.x < left + field.width;
                        });
                    });
                    if (!occupied) {
                        return row;
                    }
                }
            }

            static void st_AppendGroup(
                forms::FormLayout_t& layout,
                std::span<const form::Field> fields,
                const grid::GroupKey& groupKey,
                int startColumn,
                int startRow
            ) {
                for (const auto& field : fields) {
                    const grid::GridArea bounds{
                        .x = startColumn + field.column,
                        .y = startRow,
                        .width = field.width,
                        .height = 1,
                    };
                    layout.entries.push_back({
                        .region = { .bounds = bounds, .data = field.regionId },
                        .key = grid::RegionKey{ groupKey, field.regionId },
                    });
                    layout.contentBounds.width = std::max(layout.contentBounds.width, bounds.x + bounds.width - layout.contentBounds.x);
                    layout.contentBounds.height = std::max(layout.contentBounds.height, bounds.y + bounds.height);
                }
            }
        };
    } // namespace details

    //
    // Api
    //
    forms::FormLayout_t WorkspacePresentation::st_CreateFormLayout(std::span<const enums::GroupId> groups) {
        constexpr auto primary = form::row(
            form::field(enums::RegionId::FieldName, 2),
            form::field(enums::RegionId::FieldRank, 4),
            form::field(enums::RegionId::FieldDocumentType, 3)
        );
        static constexpr auto extensions = form::extensions(
            form::left(enums::GroupId::FormSourcePlace, form::field(enums::RegionId::FieldSourcePlace, 2)),
            form::left(enums::GroupId::FormDestinationPlace, form::field(enums::RegionId::FieldDestinationPlace, 2)),
            form::left(enums::GroupId::FormEventPlace, form::field(enums::RegionId::FieldEventPlace, 2)),
            form::right(enums::GroupId::FormArrivalDate, form::field(enums::RegionId::FieldArrivalDate, 2)),
            form::right(enums::GroupId::FormDepartureTerm, form::field(enums::RegionId::FieldDepartureTerm, 2)),
            form::right(enums::GroupId::FormStatusChangeDate, form::field(enums::RegionId::FieldStatusChangeDate, 2)),
            form::below(
                enums::GroupId::FormDocument,
                form::anchor({ enums::GroupId::Form }, enums::RegionId::FieldDocumentType),
                form::row(
                    form::field(enums::RegionId::FieldDocumentKind, 2),
                    form::field(enums::RegionId::FieldDocumentNumber, 3),
                    form::field(enums::RegionId::FieldDocumentDate, 1)
                )
            )
        );
        static constexpr auto extensionViews = extensions.Views();
        const details::FormComposition formComposition{
            .gridBounds = {
                .x = -4,
                .y = 0,
                .width = 14,
                .height = 5,
            },
            .primary = primary,
            .extensions = extensionViews,
        };
        return formComposition.CreateLayout(groups);
    }

    grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> WorkspacePresentation::st_CreateCandidateLayout(
        const forms::FormLayout_t& formLayout,
        std::span<const enums::GroupId> formGroups,
        std::span<const tables::CandidateRecord> candidates
    ) {
        // Берём поля верхней строки в порядке их размещения на общей оси.
        std::vector<forms::FormLayout_t::Region_t> fields;
        for (const auto& [region, key] : formLayout.entries) {
            if (region.bounds.y == formLayout.gridBounds.y) {
                fields.push_back(region);
            }
        }
        if (fields.empty()) {
            return {};
        }
        std::ranges::sort(fields, {}, [](const auto& region) { return region.bounds.x; });

        // Сохраняем ширины полей и промежутки между ними.
        tables::TablePresentation tablePresentation{};
        int right = fields.front().bounds.x;
        std::map<enums::RegionId, int> columnIndices;
        int index = 0;
        for (const auto& field : fields) {
            const auto& bounds = field.bounds;
            if (bounds.x > right) {
                tablePresentation.columns.push_back({ .index = index++, .units = bounds.x - right });
            }
            columnIndices.emplace(field.data, index);
            tablePresentation.columns.push_back({ .index = index++, .units = bounds.width });
            right = bounds.x + bounds.width;
        }
        tablePresentation.rows.push_back({ .index = 0, .units = 2 });

        // Для каждого кандидата размещаем основную строку и заполненные расширения.
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        const auto columns = tablePresentation.columns.size();
        std::vector<Table_t::Row_t> rows;
        for (const auto& candidate : candidates) {
            auto& mainRow = rows.emplace_back(columns);
            for (const auto& [id, column] : columnIndices) {
                if (const auto value = candidate.values.find(id); value != candidate.values.end()) {
                    mainRow[column] = value->second;
                }
            }
            const auto firstDetail = rows.size();
            // Каждая группа последовательно забирает свои записи в порядке объявления кандидата.
            std::map<enums::GroupId, decltype(candidate.extensions.cbegin())> nextByGroup;
            for (const auto group : formGroups) {
                auto& next = nextByGroup.try_emplace(group, candidate.extensions.cbegin()).first->second;
                next = std::ranges::find(next, candidate.extensions.cend(), group, &tables::CandidateExtension::group);
                if (next != candidate.extensions.cend()) {
                    details::AppendCandidateExtension(rows, firstDetail, columns, columnIndices, *next);
                    ++next;
                }
            }
        }
        auto table = Table_t::st_FromRows(std::vector<std::wstring>(columns), std::move(rows));
        tables::PresentedTable presentedTable(std::move(table), tablePresentation, columnIndices);
        const grid::GridArea tableBounds{
            .x = fields.front().bounds.x,
            .width = presentedTable.width,
            .height = presentedTable.height,
        };
        grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> gridLayoutData{};
        gridLayoutData.gridBounds = tableBounds;
        gridLayoutData.contentBounds = tableBounds;
        gridLayoutData.entries.push_back({
            .region = {
                .bounds = tableBounds,
                .data = std::move(presentedTable),
                .presentation = { .showBackgroundGridLines = false },
            },
            .key = grid::RegionKey{ { enums::GroupId::Candidates }, enums::RegionId::CandidatesTable },
        });
        return gridLayoutData;
    }
}