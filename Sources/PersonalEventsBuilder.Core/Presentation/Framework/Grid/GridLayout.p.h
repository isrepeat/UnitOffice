#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridLayoutData.h"

#include "GridPlacement.p.h"

#include <type_traits>
#include <algorithm>
#include <stdexcept>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
#include <span>

namespace unitoffice::personaleventsbuilder::core::presentation::framework::grid {
    template<typename TData, typename TKey>
    class GridLayout {
        using Layout_t = GridLayoutData<TData, TKey>;
        using Entry_t = typename Layout_t::Entry_t;
        using Coordinate_t = std::int64_t;

    public:
        explicit GridLayout(Layout_t& layout)
            : layout{ layout } {
        }

        GridArea Bounds(const TKey& key) const {
            if (const auto* region = this->layout.Find(key)) {
                return region->bounds;
            }
            throw std::invalid_argument("Unknown region anchor");
        }

        bool IsFree(GridArea area) const {
            GridCompositor::st_At(area.Origin(), area.Size());
            return std::ranges::none_of(this->layout.entries, [&](const auto& entry) {
                return GridCompositor::st_Intersects(area, entry.region.bounds);
            });
        }

        GridArea Add(Entry_t entry, std::optional<GridPlacement> placement = std::nullopt) {
            return this->Place({ &entry, 1 }, placement);
        }

        GridArea Add(std::vector<Entry_t>&& entries, std::optional<GridPlacement> placement = std::nullopt) {
            return this->Place(entries, placement);
        }

        GridArea Add(std::span<const Entry_t> entries, std::optional<GridPlacement> placement = std::nullopt) {
            return this->Add(std::vector<Entry_t>{ entries.begin(), entries.end() }, placement);
        }

    private:
        Layout_t& layout;

        GridArea Validate(std::span<const Entry_t> entries) const {
            if (entries.empty()) {
                throw std::invalid_argument("Empty grid placement");
            }
            GridArea bounds{};
            for (auto item = entries.begin(); item != entries.end(); ++item) {
                const auto area = item->region.bounds;
                if (area.width <= 0 || area.height <= 0) {
                    throw std::invalid_argument("Invalid region size");
                }
                if (item->key && this->layout.Find(*item->key)) {
                    throw std::invalid_argument("Duplicate region key");
                }
                for (auto previous = entries.begin(); previous != item; ++previous) {
                    if ((item->key && previous->key == item->key) || GridCompositor::st_Intersects(previous->region.bounds, area)) {
                        throw std::invalid_argument("Duplicate or overlapping regions");
                    }
                }
                bounds = GridCompositor::st_Union(bounds, area);
            }
            return bounds;
        }

        static Coordinate_t st_Clearance(int direction, GridRange moving, GridRange occupied) {
            return direction > 0 ? occupied.End() - moving.offset : moving.End() - occupied.offset;
        }

        static int st_Shift(int start, int direction, Coordinate_t distance) {
            const auto value = start + direction * distance;
            if (!std::in_range<int>(value)) {
                throw std::overflow_error("Grid coordinate overflow");
            }
            return static_cast<int>(value);
        }

        GridArea Place(std::span<Entry_t> entries, const std::optional<GridPlacement>& placement) {
            // Без якоря сохраняем координаты, заданные в самих регионах.
            const auto bounds = this->Validate(entries);
            auto point = bounds.Origin();
            int dx = 0;
            int dy = 0;
            if (placement) {
                const auto direction = placement->direction;
                point = GridCompositor::st_Place(
                    placement->anchor,
                    bounds.Size(),
                    direction,
                    placement->alignment,
                    placement->gap
                ).Origin();
                if (placement->collisionPolicy == enums::CollisionPolicy::FindFree) {
                    dx = (direction == enums::GridDirection::Right) - (direction == enums::GridDirection::Left);
                    dy = (direction == enums::GridDirection::Below) - (direction == enums::GridDirection::Above);
                }
            }

            // Проверяем регионы по отдельности, чтобы оставлять свободными промежутки.
            const auto translated = [&](GridArea area) {
                return GridCompositor::st_Rebase(area, bounds.Origin(), point);
            };
            for (;;) {
                Coordinate_t shift = 0;
                for (const auto& item : entries) {
                    const auto area = translated(item.region.bounds);
                    for (const auto& entry : this->layout.entries) {
                        const auto& occupied = entry.region.bounds;
                        if (!GridCompositor::st_Intersects(area, occupied)) {
                            continue;
                        }
                        if (!dx && !dy) {
                            throw std::invalid_argument("Grid placement overlaps another region");
                        }
                        const auto distance = dx
                            ? GridLayout::st_Clearance(dx, area.Horizontal(), occupied.Horizontal())
                            : GridLayout::st_Clearance(dy, area.Vertical(), occupied.Vertical());
                        shift = std::max(shift, distance);
                    }
                }
                if (!shift) {
                    break;
                }
                point.x = st_Shift(point.x, dx, shift);
                point.y = st_Shift(point.y, dy, shift);
            }

            // До изменения раскладки проверяем границы и резервируем место для всего набора.
            const auto result = translated(bounds);
            const auto content = GridCompositor::st_Union(this->layout.contentBounds, result);
            const auto grid = GridCompositor::st_Union(this->layout.gridBounds, content);
            auto& target = this->layout.entries;
            if (entries.size() > target.max_size() - target.size()) {
                throw std::length_error("Too many grid regions");
            }
            static_assert(std::is_nothrow_move_constructible_v<Entry_t>);
            target.reserve(target.size() + entries.size());
            for (auto& entry : entries) {
                entry.region.bounds = translated(entry.region.bounds);
                target.push_back(std::move(entry));
            }
            this->layout.contentBounds = content;
            this->layout.gridBounds = grid;
            return result;
        }
    };
}