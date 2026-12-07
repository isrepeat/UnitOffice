#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Enums/Placement.h"

#include <initializer_list>
#include <algorithm>
#include <stdexcept>
#include <optional>
#include <utility>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        constexpr int nameWidth = 2;
        constexpr int rankWidth = 4;

        struct CandidateFieldRule {
            enums::FormGroupId group;
            enums::FormFieldId source;
            enums::FormFieldId column;
            const wchar_t* prefix;
        };

        static void st_AppendCandidateExtension(
            std::vector<unitoffice::excel::core::Table<std::wstring>::Row>& rows,
            std::size_t firstDetail,
            std::size_t columnCount,
            const std::map<enums::FormFieldId, int>& columnIndices,
            const tables::CandidateExtension& candidateExtension
        ) {
            using FieldId = enums::FormFieldId;
            constexpr CandidateFieldRule rules[] = {
                { enums::FormGroupId::Document, FieldId::DocumentKind, FieldId::DocumentType, L"" },
                { enums::FormGroupId::Document, FieldId::DocumentNumber, FieldId::DocumentType, L"№ " },
                { enums::FormGroupId::Document, FieldId::DocumentDate, FieldId::DocumentType, L"" },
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

        struct Field {
            enums::FormFieldId id;
            int column;
            int width;
        };

        struct Extension {
            enums::FormGroupId id;
            enums::Placement placement;
            std::initializer_list<Field> fields;
            std::optional<enums::FormFieldId> anchor;
        };

        struct FormComposition {
            grid::GridArea gridBounds;
            std::span<const Field> primary;
            std::span<const Extension> extensions;

            forms::FormLayout CreateLayout(std::span<const enums::FormGroupId> groups) const {
                forms::FormLayout layout{};
                // Сначала формируем верхний ряд. Координаты во всех группах локальные.
                this->AppendExtensions(layout, groups, enums::Placement::Left);
                // Переносим левые группы в отрицательные столбцы, сохраняя их порядок.
                layout.contentBounds.x = -layout.contentBounds.width;
                for (auto& region : layout.regions) {
                    region.bounds.x += layout.contentBounds.x;
                }
                FormComposition::st_AppendGroup(layout, this->primary, 0, 0);
                this->AppendExtensions(layout, groups, enums::Placement::Right);

                // Привязанные группы размещаем после полей, на которые они ссылаются.
                this->AppendExtensions(layout, groups, enums::Placement::Below);

                // Все режимы формы занимают полную ширину сетки, а высоту задают размещённые поля.
                layout.gridBounds = this->gridBounds;
                int left = layout.gridBounds.x;
                int right = left + layout.gridBounds.width;
                for (const auto& region : layout.regions) {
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
                forms::FormLayout& layout,
                std::span<const enums::FormGroupId> groups,
                enums::Placement placement
            ) const {
                for (const auto id : groups) {
                    const auto& extension = this->FindExtension(id);
                    if (extension.placement == placement) {
                        const bool below = placement == enums::Placement::Below;
                        int column = layout.contentBounds.x + layout.contentBounds.width;
                        int row = 0;
                        if (below) {
                            layout.belowGroups.push_back(id);
                            const auto* anchor = layout.FindRegion(extension.anchor.value());
                            if (!anchor) {
                                throw std::logic_error("Missing form anchor");
                            }
                            column = anchor->bounds.x;
                            row = FormComposition::st_FindFreeRow(layout, extension, anchor->bounds);
                        }
                        FormComposition::st_AppendGroup(
                            layout,
                            extension.fields,
                            column,
                            row
                        );
                    }
                }
            }

            const Extension& FindExtension(enums::FormGroupId id) const {
                const auto found = std::ranges::find(this->extensions, id, &Extension::id);
                if (found == this->extensions.end()) {
                    throw std::invalid_argument("Unknown form group");
                }
                return *found;
            }

            static int st_FindFreeRow(const forms::FormLayout& layout, const Extension& extension, const grid::GridArea& anchor) {
                // Проверяем занятые ячейки каждого поля, начиная сразу под якорем.
                for (int row = anchor.y + anchor.height; ; ++row) {
                    const bool occupied = std::ranges::any_of(extension.fields, [&](const Field& field) {
                        const int left = anchor.x + field.column;
                        return std::ranges::any_of(layout.regions, [&](const auto& region) {
                            const auto& bounds = region.bounds;
                            return bounds.y == row && left < bounds.x + bounds.width && bounds.x < left + field.width;
                        });
                    });
                    if (!occupied) {
                        return row;
                    }
                }
            }

            static void st_AppendGroup(
                forms::FormLayout& layout,
                std::span<const Field> fields,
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
                    layout.regions.push_back({
                        .bounds = bounds,
                        .content = field.id,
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
    forms::FormLayout WorkspacePresentation::st_CreateFormLayout(std::span<const enums::FormGroupId> groups) {
        using enums::FormFieldId;
        constexpr details::Field primary[] = {
            { FormFieldId::Name, 0, details::nameWidth },
            { FormFieldId::Rank, details::nameWidth, details::rankWidth },
            { FormFieldId::DocumentType, details::nameWidth + details::rankWidth, 3 },
        };
        const details::Extension extensions[] = {
            { enums::FormGroupId::SourcePlace, enums::Placement::Left, { { FormFieldId::SourcePlace, 0, 2 } }, {} },
            { enums::FormGroupId::DestinationPlace, enums::Placement::Left, { { FormFieldId::DestinationPlace, 0, 2 } }, {} },
            { enums::FormGroupId::EventPlace, enums::Placement::Left, { { FormFieldId::EventPlace, 0, 2 } }, {} },
            { enums::FormGroupId::ArrivalDate, enums::Placement::Right, { { FormFieldId::ArrivalDate, 0, 2 } }, {} },
            { enums::FormGroupId::DepartureTerm, enums::Placement::Right, { { FormFieldId::DepartureTerm, 0, 2 } }, {} },
            { enums::FormGroupId::StatusChangeDate, enums::Placement::Right, { { FormFieldId::StatusChangeDate, 0, 2 } }, {} },
            {
                .id = enums::FormGroupId::Document,
                .placement = enums::Placement::Below,
                .fields = {
                    { FormFieldId::DocumentKind, 0, 2 },
                    { FormFieldId::DocumentNumber, 2, 3 },
                    { FormFieldId::DocumentDate, 5, 1 },
                },
                .anchor = FormFieldId::DocumentType,
            },
        };
        const details::FormComposition formComposition{
            .gridBounds = {
                .x = -4,
                .y = 0,
                .width = 14,
                .height = 5,
            },
            .primary = primary,
            .extensions = extensions,
        };
        return formComposition.CreateLayout(groups);
    }

    grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>> WorkspacePresentation::st_CreateCandidateLayout(
        const forms::FormLayout& formLayout,
        std::span<const tables::CandidateRecord> candidates
    ) {
        // Берём поля верхней строки в порядке их размещения на общей оси.
        std::vector<grid::GridRegion<enums::FormFieldId>> fields;
        for (const auto& region : formLayout.regions) {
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
        std::map<enums::FormFieldId, int> columnIndices;
        int index = 0;
        for (const auto& field : fields) {
            const auto& bounds = field.bounds;
            if (bounds.x > right) {
                tablePresentation.columns.push_back({ .index = index++, .units = bounds.x - right });
            }
            columnIndices.emplace(field.content, index);
            tablePresentation.columns.push_back({ .index = index++, .units = bounds.width });
            right = bounds.x + bounds.width;
        }
        tablePresentation.rows.push_back({ .index = 0, .units = 2 });

        // Для каждого кандидата размещаем основную строку и заполненные расширения.
        using Table = unitoffice::excel::core::Table<std::wstring>;
        const auto columns = tablePresentation.columns.size();
        std::vector<Table::Row> rows;
        for (const auto& candidate : candidates) {
            auto& mainRow = rows.emplace_back(columns);
            for (const auto& [id, column] : columnIndices) {
                if (const auto value = candidate.values.find(id); value != candidate.values.end()) {
                    mainRow[column] = value->second;
                }
            }
            const auto firstDetail = rows.size();
            std::map<enums::FormGroupId, std::size_t> occurrences;
            for (const auto group : formLayout.belowGroups) {
                const auto occurrence = occurrences[group]++;
                const auto extension = std::ranges::find_if(candidate.extensions, [&](const auto& item) {
                    return item.group == group && item.occurrence == occurrence;
                });
                if (extension != candidate.extensions.end()) {
                    details::st_AppendCandidateExtension(rows, firstDetail, columns, columnIndices, *extension);
                }
            }
        }
        auto table = Table::st_FromRows(std::vector<std::wstring>(columns), std::move(rows));
        tables::PresentedTable presentedTable(std::move(table), tablePresentation);
        const grid::GridArea tableBounds{
            .x = fields.front().bounds.x,
            .width = presentedTable.width,
            .height = presentedTable.height,
        };
        grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>> gridLayoutData{};
        gridLayoutData.gridBounds = tableBounds;
        gridLayoutData.contentBounds = tableBounds;
        gridLayoutData.regions.push_back({
            .bounds = tableBounds,
            .content = std::move(presentedTable),
            .presentation = {
                .showBackgroundGridLines = false,
            },
        });
        return gridLayoutData;
    }
}