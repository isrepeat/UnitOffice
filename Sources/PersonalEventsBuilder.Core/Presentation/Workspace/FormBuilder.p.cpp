#include "FormBuilder.p.h"

#include "../Grid/GridLayout.p.h"

#include "FormComposition.p.h"

#include <algorithm>
#include <stdexcept>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    namespace details {
        using Entry_t = GridLayout_t::Entry;

        // Одна декларация может входить в разные строки, но внутри строки ключи уникальны.
        constexpr bool HasUniqueRegionIds(const auto& regions) {
            for (std::size_t i = 0; i < regions.size(); ++i) {
                for (std::size_t j = 0; j < i; ++j) {
                    if (regions[i].content->regionId == regions[j].content->regionId) {
                        return false;
                    }
                }
            }
            return true;
        }

        static_assert(HasUniqueRegionIds(FormComposition::primary.regions));
        static_assert(HasUniqueRegionIds(FormComposition::buttons.regions));
        static_assert(std::ranges::all_of(FormComposition::extensions, [](const auto& extension) {
            return HasUniqueRegionIds(extension.fields);
        }));

        std::vector<Entry_t> CreateFields(
            enums::GroupId groupId,
            std::span<const grid::GridRegion<const form::FormFieldLayoutDesc*>> fields,
            enums::Placement placement,
            std::uint64_t occurrence = 0
        ) {
            std::vector<Entry_t> entries;
            entries.reserve(fields.size());
            for (const auto& field : fields) {
                entries.push_back({
                    .region = {
                        .bounds = field.bounds,
                        .content = std::make_shared<FieldContent>(*field.content, placement),
                        .presentation = { .showBackgroundGridLines = false },
                    },
                    .key = RegionKey{ groupId, field.content->regionId, occurrence },
                });
            }
            return entries;
        }

        std::uint64_t NextOccurrence(const GridLayout_t& layout, enums::GroupId groupId) {
            std::uint64_t next = 0;
            for (const auto& entry : layout.entries) {
                if (entry.key && entry.key->groupId == groupId) {
                    if (entry.key->occurrence == (std::numeric_limits<std::uint64_t>::max)()) {
                        throw std::overflow_error("Document occurrence overflow");
                    }
                    next = std::max(next, entry.key->occurrence + 1);
                }
            }
            return next;
        }

        const form::Extension& FindExtension(enums::GroupId groupId) {
            const auto& extensions = FormComposition::extensions;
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
    GridLayout_t FormBuilder::st_CreateLayout(std::span<const enums::GroupId> groups) {
        GridLayout_t data{};
        data.contentBounds = FormComposition::formBounds;
        grid::GridLayout layout{ data };
        const auto root = layout.Add(
            details::CreateFields(enums::GroupId::Form, FormComposition::primary.regions, enums::Placement::Primary)
        );

        // Слева добавляем группы в обратном порядке, начиная с ближайшей к основной строке.
        auto left = root;
        for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
            const auto& extension = details::FindExtension(*it);
            if (extension.placement == enums::Placement::Left) {
                left = layout.Add(
                    details::CreateFields(extension.groupId, extension.fields, extension.placement),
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
                    details::CreateFields(extension.groupId, extension.fields, extension.placement),
                    grid::GridPlacement{ right, enums::GridDirection::Right }
                );
            }
        }

        // Размещаем кнопки относительно полей формы.
        for (const auto& button : FormComposition::buttons.regions) {
            const auto& desc = *button.content;
            layout.Add(
                GridLayout_t::Entry{
                    .region = {
                        .bounds = button.bounds,
                        .content = ButtonContent{ desc.regionId },
                        .presentation = button.presentation,
                    },
                    .key = RegionKey{ desc.groupId, desc.regionId },
                },
                grid::GridPlacement{ desc.anchor, desc.direction }
            );
        }
        return data;
    }

    void FormBuilder::st_AppendDocument(GridLayout_t& layout) {
        const auto& extension = details::FindExtension(enums::GroupId::FormExDocument);
        grid::GridLayout gridLayout{ layout };
        const auto occurrence = details::NextOccurrence(layout, extension.groupId);
        gridLayout.Add(
            details::CreateFields(extension.groupId, extension.fields, extension.placement, occurrence),
            grid::GridPlacement{
                .anchor = extension.anchor.value(),
                .direction = enums::GridDirection::Below,
                .collisionPolicy = enums::CollisionPolicy::FindFree,
            }
        );
    }
}