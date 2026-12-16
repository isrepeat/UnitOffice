#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspacePresentation.h"

#include "FormComposition.p.h"

#include <string_view>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <limits>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        using Layout_t = grid::GridLayout<forms::FormRegionData_t>;
        using Group_t = grid::GridGroup<forms::FormRegionData_t>;

        Group_t CreateFieldGroup(enums::GroupId groupId, std::span<const form::Field> fields, enums::Placement placement) {
            Group_t group{ groupId, {} };
            for (const auto& field : fields) {
                group.items.push_back({
                    .id = field.regionId,
                    .region = {
                        .bounds = { field.column, 0, field.width, field.height },
                        .data = forms::FormFieldDesc{
                            .caption = field.caption,
                            .placement = placement,
                            .fieldBinding = field.fieldBinding,
                        },
                        .presentation = { .showBackgroundGridLines = false },
                    },
                });
            }
            return group;
        }

        const form::Extension& FindExtension(enums::GroupId groupId) {
            const auto& extensions = form::composition::extensionViews;
            const auto found = std::ranges::find(extensions, groupId, &form::Extension::groupId);
            if (found == extensions.end()) {
                throw std::invalid_argument("Unknown form group");
            }
            return *found;
        }
    } // namespace details

    //
    // Api
    //
    forms::FormLayout_t WorkspacePresentation::st_CreateFormLayout(std::span<const enums::GroupId> groups) {
        forms::FormLayout_t data{};
        data.contentBounds = geometry::formBounds;
        details::Layout_t layout{ data };
        const auto root = layout.Add(
            details::CreateFieldGroup(enums::GroupId::Form, form::composition::primary, enums::Placement::Primary),
            grid::GridPoint{ 0, 0 }
        );

        // Слева добавляем группы в обратном порядке, начиная с ближайшей к основной строке.
        auto left = root;
        for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
            const auto& extension = details::FindExtension(*it);
            if (extension.placement == enums::Placement::Left) {
                left = layout.Add(
                    details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                    grid::GridPlacement{ left, enums::GridDirection::Left }
                );
            }
        }

        // Справа группы следуют в порядке, заданном режимом.
        auto right = root;
        for (const auto id : groups) {
            const auto& extension = details::FindExtension(id);
            if (extension.placement == enums::Placement::Right) {
                right = layout.Add(
                    details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
                    grid::GridPlacement{ right, enums::GridDirection::Right }
                );
            }
        }

        // Размещаем кнопки относительно полей формы.
        for (const auto& button : form::composition::buttons) {
            layout.Add(button.CreateGroup(), button.gridPlacement);
        }
        return data;
    }

    void WorkspacePresentation::st_AppendDocument(forms::FormLayout_t& layout) {
        const auto& extension = details::FindExtension(enums::GroupId::FormExDocument);
        details::Layout_t{ layout }.Add(
            details::CreateFieldGroup(extension.groupId, extension.fields, extension.placement),
            grid::GridPlacement{
                .anchor = extension.anchor.value(),
                .direction = enums::GridDirection::Below,
                .collisionPolicy = enums::CollisionPolicy::FindFree,
            }
        );
    }

    grid::GridLayoutData<std::variant<std::monostate, tables::PresentedTable>, grid::RegionKey> WorkspacePresentation::st_CreateCandidateLayout(
        const forms::FormLayout_t& formLayout,
        std::span<const CandidateRecord> candidates,
        enums::CandidateGroup candidateGroup
    ) {
        // Повторяем порядок, ширины и промежутки полей верхнего ряда формы.
        std::vector<const forms::FormLayout_t::Region_t*> fields;
        for (const auto& [region, key] : formLayout.entries) {
            const auto* field = std::get_if<forms::FormFieldDesc>(&region.data);
            if (field && field->placement != enums::Placement::Below) {
                fields.push_back(&region);
            }
        }
        if (fields.empty()) {
            return {};
        }
        std::ranges::sort(fields, {}, [](const auto* field) {
            return field->bounds.x;
        });
        tables::TablePresentation tablePresentation{};
        std::vector<std::wstring> titles;
        std::vector<forms::CandidateReader_t> members;
        int right = fields.front()->bounds.x;
        auto appendColumn = [&](int width, std::wstring_view title, forms::CandidateReader_t member) {
            tablePresentation.columns.push_back({ .index = static_cast<int>(titles.size()), .units = width });
            titles.emplace_back(title);
            members.push_back(member);
        };
        for (const auto* field : fields) {
            const auto& bounds = field->bounds;
            if (bounds.x > right) {
                appendColumn(bounds.x - right, L"", nullptr);
            }
            const auto& data = std::get<forms::FormFieldDesc>(field->data);
            const auto& binding = data.fieldBinding;
            const auto reader = binding.ColumnFor(candidateGroup);
            appendColumn(bounds.width, binding.candidateTitle ? binding.candidateTitle : data.caption, reader);
            right = bounds.x + bounds.width;
        }
        tablePresentation.rows.push_back({ .index = 0, .units = geometry::headerHeight });

        // Для каждого кандидата сохраняем строку и её метаданные в одном порядке.
        using Table_t = unitoffice::excel::core::Table<std::wstring>;
        std::vector<Table_t::Row_t> rows;
        std::vector<std::vector<CandidateExtension_t>> rowExtensions;
        for (const auto& candidate : candidates) {
            auto& row = rows.emplace_back();
            if (rows.size() >= std::numeric_limits<int>::max()) {
                throw std::out_of_range("Candidate row exceeds the supported grid dimensions");
            }
            tablePresentation.rows.push_back({
                .index = static_cast<int>(rows.size()),
                .units = candidate.extensions.empty() ? geometry::rowHeight : geometry::expandedRowHeight,
            });
            rowExtensions.push_back(candidate.extensions);
            for (const auto member : members) {
                row.push_back(member ? member(candidate).text : std::wstring{});
            }
        }
        tables::CandidateTable table(
            Table_t::st_FromRows(std::move(titles), std::move(rows)),
            std::move(rowExtensions)
        );
        tables::PresentedTable presentedTable(std::move(table), tablePresentation);
        const grid::GridArea tableBounds{
            .x = fields.front()->bounds.x,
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