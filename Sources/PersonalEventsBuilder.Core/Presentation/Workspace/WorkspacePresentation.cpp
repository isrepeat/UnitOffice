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

        struct Field {
            enums::FormFieldId id;
            grid::GridArea bounds;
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
                layout.contentBounds.x = layout.gridBounds.x;
                layout.contentBounds.width = layout.gridBounds.width;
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
                int width = 0;
                int height = 0;
                for (const auto& field : extension.fields) {
                    width = std::max(width, field.bounds.x + field.bounds.width);
                    height = std::max(height, field.bounds.y + field.bounds.height);
                }

                // После сдвига проверяем всю группу повторно: ниже может оказаться другой документ.
                int row = anchor.y + anchor.height;
                for (;;) {
                    int next = row;
                    for (const auto& region : layout.regions) {
                        const auto& area = region.bounds;
                        if (anchor.x < area.x + area.width && anchor.x + width > area.x &&
                            row < area.y + area.height && row + height > area.y) {
                            next = std::max(next, area.y + area.height);
                        }
                    }
                    if (next == row) {
                        return row;
                    }
                    row = next;
                }
            }

            static void st_AppendGroup(
                forms::FormLayout& layout,
                std::span<const Field> fields,
                int startColumn,
                int startRow
            ) {
                for (const auto& field : fields) {
                    auto bounds = field.bounds;
                    bounds.x += startColumn;
                    bounds.y += startRow;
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
            { FormFieldId::Name, { 0, 0, details::nameWidth, 1 } },
            { FormFieldId::Rank, { details::nameWidth, 0, details::rankWidth, 2 } },
            { FormFieldId::DocumentType, { 1, 2, 3, 1 } },
        };
        const details::Extension extensions[] = {
            { enums::FormGroupId::SourcePlace, enums::Placement::Left, { { FormFieldId::SourcePlace, { 0, 0, 2, 1 } } }, {} },
            { enums::FormGroupId::DestinationPlace, enums::Placement::Left, { { FormFieldId::DestinationPlace, { 0, 0, 2, 1 } } }, {} },
            { enums::FormGroupId::EventPlace, enums::Placement::Left, { { FormFieldId::EventPlace, { 0, 0, 2, 1 } } }, {} },
            { enums::FormGroupId::ArrivalDate, enums::Placement::Right, { { FormFieldId::ArrivalDate, { 0, 0, 2, 1 } } }, {} },
            { enums::FormGroupId::DepartureTerm, enums::Placement::Right, { { FormFieldId::DepartureTerm, { 0, 0, 2, 1 } } }, {} },
            { enums::FormGroupId::StatusChangeDate, enums::Placement::Right, { { FormFieldId::StatusChangeDate, { 0, 0, 2, 1 } } }, {} },
            {
                .id = enums::FormGroupId::Document,
                .placement = enums::Placement::Below,
                .fields = {
                    { FormFieldId::DocumentKind, { 0, 0, 2, 1 } },
                    { FormFieldId::DocumentNumber, { 2, 0, 3, 1 } },
                    { FormFieldId::DocumentDate, { 5, 0, 1, 1 } },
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
        const forms::FormLayout& formLayout
    ) {
        // Берём поля верхней строки в порядке их размещения на общей оси.
        std::vector<grid::GridArea> fields;
        for (const auto& region : formLayout.regions) {
            if (region.bounds.y == formLayout.gridBounds.y) {
                fields.push_back(region.bounds);
            }
        }
        if (fields.empty()) {
            return {};
        }
        std::ranges::sort(fields, {}, &grid::GridArea::x);

        // Сохраняем ширины полей и промежутки между ними.
        tables::TablePresentation tablePresentation{};
        int right = fields.front().x;
        int index = 0;
        for (const auto& bounds : fields) {
            if (bounds.x > right) {
                tablePresentation.columns.push_back({ .index = index++, .units = bounds.x - right });
            }
            tablePresentation.columns.push_back({ .index = index++, .units = bounds.width });
            right = bounds.x + bounds.width;
        }
        tablePresentation.rows.push_back({ .index = 0, .units = 2 });

        // Пока сохраняем две пустые строки для кандидатов.
        using Table = unitoffice::excel::core::Table<std::wstring>;
        const auto columns = tablePresentation.columns.size();
        auto table = Table::st_FromRows(std::vector<std::wstring>(columns), std::vector<Table::Row>(2, Table::Row(columns)));
        tables::PresentedTable presentedTable(std::move(table), tablePresentation);
        const grid::GridArea tableBounds{
            .x = fields.front().x,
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