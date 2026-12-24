#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"

#include "../../Form/FormButtonLayoutDesc.p.h"
#include "../../Grid/GridLayout.p.h"
#include "../Composition/LayoutSchemas.p.h"

#include <algorithm>
#include <stdexcept>
#include <optional>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct FormBuilder {
    private:
        struct GroupBuilder {
            using Entry_t = GridLayout_t::Entry_t;

            static enums::Placement Placement(std::optional<enums::GridDirection> direction) {
                if (!direction) {
                    return enums::Placement::Primary;
                }
                switch (*direction) {
                    case enums::GridDirection::Left: return enums::Placement::Left;
                    case enums::GridDirection::Right: return enums::Placement::Right;
                    case enums::GridDirection::Above: return enums::Placement::Above;
                    case enums::GridDirection::Below: return enums::Placement::Below;
                    default: throw std::invalid_argument("Unknown grid direction");
                }
            }

            static Entry_t CreateEntry(const auto& group, const grid::GridRegion<const form::FormFieldLayoutDesc*>& field, std::uint64_t occurrence) {
                return {
                    .region = {
                        .bounds = field.bounds,
                        .content = std::make_shared<FieldContent>(*field.content, GroupBuilder::Placement(group.direction)),
                        .presentation = { .showBackgroundGridLines = false },
                    },
                    .key = RegionKey{ group.key, field.content->regionId, occurrence },
                };
            }

            static Entry_t CreateEntry(const auto& group, const grid::GridRegion<const form::FormButtonLayoutDesc*>& button, std::uint64_t occurrence) {
                return {
                    .region = {
                        .bounds = button.bounds,
                        .content = ButtonContent{ button.content->regionId },
                        .presentation = button.presentation,
                    },
                    .key = RegionKey{ group.key, button.content->regionId, occurrence },
                };
            }

            static std::vector<Entry_t> CreateEntries(const auto& group, std::uint64_t occurrence = 0) {
                const auto& regions = group.gridComposition.regions;
                std::vector<Entry_t> entries;
                entries.reserve(regions.size());
                for (const auto& region : regions) {
                    entries.push_back(GroupBuilder::CreateEntry(group, region, occurrence));
                }
                return entries;
            }

            static std::uint64_t NextOccurrence(const GridLayout_t& layout, enums::GroupId groupId) {
                std::uint64_t next = 0;
                for (const auto& entry : layout.entries) {
                    if (entry.key && entry.key->groupId == groupId) {
                        if (entry.key->occurrence == (std::numeric_limits<std::uint64_t>::max)()) {
                            throw std::overflow_error("Form group occurrence overflow");
                        }
                        next = std::max(next, entry.key->occurrence + 1);
                    }
                }
                return next;
            }

            static grid::GridArea AddGroup(GridLayout_t& data, const auto& group, grid::GridArea anchor) {
                const auto occurrence = GroupBuilder::NextOccurrence(data, group.key);
                grid::GridLayout gridLayout{
                    data,
                };
                return gridLayout.Add(
                    GroupBuilder::CreateEntries(group, occurrence),
                    grid::GridPlacement{
                        .anchor = anchor,
                        .direction = group.direction.value(),
                        .collisionPolicy = occurrence > 0 ? enums::CollisionPolicy::FindFree : enums::CollisionPolicy::Reject,
                    }
                );
            }
        };

    public:
        template<class TGroups>
        static GridLayout_t st_CreateLayout(const FormLayoutSchema<TGroups>& schema, std::span<const enums::GroupId> groupIds) {
            // Режим начинается с основной группы, относительно неё размещаются остальные.
            const auto& primary = schema.composition.Primary();
            if (groupIds.empty() || groupIds.front() != primary.key) {
                throw std::invalid_argument("Expected primary form group");
            }
            GridLayout_t data{};
            data.contentBounds = schema.formBounds;
            grid::GridLayout gridLayout{
                data,
            };
            const auto root = gridLayout.Add(GroupBuilder::CreateEntries(primary));

            // Группы без явного якоря продолжают ряд от соответствующего края формы.
            auto left = root;
            auto right = root;
            const auto placeFn = [&](const auto& group) {
                auto& edge = group.direction == enums::GridDirection::Left ? left : right;
                const bool horizontal = group.direction == enums::GridDirection::Left || group.direction == enums::GridDirection::Right;
                const auto anchor = group.anchor.value_or(horizontal ? edge : root);
                const auto bounds = GroupBuilder::AddGroup(data, group, anchor);
                if (horizontal && !group.anchor) {
                    edge = bounds;
                }
            };

            // Слева начинаем с ближайшей к основной строке группы.
            const auto extensions = groupIds.subspan(1);
            const auto placeLeftFn = [&](const auto& group) {
                if (group.direction == enums::GridDirection::Left) {
                    placeFn(group);
                }
            };
            for (auto it = extensions.rbegin(); it != extensions.rend(); ++it) {
                schema.composition.Visit(*it, placeLeftFn);
            }

            // Остальные группы следуют в порядке режима, включая повторные группы.
            const auto placeRemainingFn = [&](const auto& group) {
                if (group.direction != enums::GridDirection::Left) {
                    placeFn(group);
                }
            };
            for (const auto groupId : extensions) {
                schema.composition.Visit(groupId, placeRemainingFn);
            }
            return data;
        }

        template<class TGroups>
        static void st_AppendAnchoredGroup(const FormLayoutSchema<TGroups>& schema, GridLayout_t& layout, enums::GroupId groupId) {
            const auto appendFn = [&](const auto& group) {
                if (!group.direction || !group.anchor) {
                    throw std::invalid_argument("Expected an anchored form group");
                }
                GroupBuilder::AddGroup(layout, group, *group.anchor);
            };
            schema.composition.Visit(groupId, appendFn);
        }
    };
}