#pragma once
#include "../../Enums/CollisionPolicy.h"
#include "../../Enums/GridAlignment.h"
#include "../../Enums/GridDirection.h"

#include "GridLayoutData.h"
#include "RegionKey.h"

#include <algorithm>
#include <stdexcept>
#include <cstdint>
#include <utility>
#include <variant>
#include <limits>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::presentation::grid {
    struct GridPoint {
        int x;
        int y;
    };

    struct GridPlacement {
        std::variant<GroupKey, RegionKey> anchor;
        enums::GridDirection direction;
        enums::GridAlignment alignment = enums::GridAlignment::Start;
        int gap = 0;
        enums::CollisionPolicy collisionPolicy = enums::CollisionPolicy::Reject;
    };

    template<typename TData>
    struct GridGroup {
        struct Item {
            enums::RegionId id;
            GridRegion<TData> region;
        };

        enums::GroupId id;
        std::vector<Item> items;
    };

    template<typename TData>
    class GridLayout {
        using Layout_t = GridLayoutData<TData, RegionKey>;
        using Group_t = GridGroup<TData>;
        using Coordinate_t = std::int64_t;

    public:
        explicit GridLayout(Layout_t& layout)
            : layout{ layout } {
        }

        GridArea Bounds(const RegionKey& regionKey) const {
            if (const auto* region = this->layout.FindRegion(regionKey)) {
                return region->bounds;
            }
            throw std::invalid_argument("Unknown region anchor");
        }

        GridArea Bounds(const GroupKey& groupKey) const {
            GridArea bounds{};
            for (const auto& entry : this->layout.entries) {
                if (entry.key && entry.key->group == groupKey) {
                    bounds = GridLayout::st_Union(bounds, entry.region.bounds);
                }
            }
            if (!bounds.width) {
                throw std::invalid_argument("Unknown group anchor");
            }
            return bounds;
        }

        GroupKey Add(Group_t group, GridPoint gridPoint) {
            const auto bounds = GridLayout::st_Validate(group);
            return this->Place(group, gridPoint, bounds, 0, 0);
        }

        GroupKey Add(Group_t group, const GridPlacement& gridPlacement) {
            // Resolve the anchor before changing the layout.
            if (gridPlacement.gap < 0) {
                throw std::invalid_argument("Negative grid gap");
            }
            const auto anchor = std::visit(
                [this](const auto& key) {
                    return this->Bounds(key);
                },
                gridPlacement.anchor
            );
            const auto bounds = GridLayout::st_Validate(group);

            // Align on the transverse axis and search only in the requested direction.
            const int dx = (gridPlacement.direction == enums::GridDirection::Right) - (gridPlacement.direction == enums::GridDirection::Left);
            const int dy = (gridPlacement.direction == enums::GridDirection::Below) - (gridPlacement.direction == enums::GridDirection::Above);
            const auto offset = [&](int direction, int extent, int size) -> Coordinate_t {
                if (direction > 0) {
                    return Coordinate_t{ extent } + gridPlacement.gap;
                }
                if (direction < 0) {
                    return -Coordinate_t{ size } - gridPlacement.gap;
                }
                const int difference = extent - size;
                switch (gridPlacement.alignment) {
                    case enums::GridAlignment::Start: return 0;
                    case enums::GridAlignment::Center: return difference / 2;
                    case enums::GridAlignment::End: return difference;
                }
                throw std::invalid_argument("Unknown grid alignment");
            };
            const GridPoint point{
                GridLayout::st_Checked(anchor.x + offset(dx, anchor.width, bounds.width)),
                GridLayout::st_Checked(anchor.y + offset(dy, anchor.height, bounds.height)),
            };
            const bool search = gridPlacement.collisionPolicy == enums::CollisionPolicy::FindFree;
            return this->Place(group, point, bounds, search ? dx : 0, search ? dy : 0);
        }

    private:
        Layout_t& layout;

        static int st_Checked(Coordinate_t value) {
            if (!std::in_range<int>(value)) {
                throw std::overflow_error("Grid coordinate overflow");
            }
            return static_cast<int>(value);
        }

        static GridArea st_Union(GridArea a, GridArea b) {
            const auto right = Coordinate_t{ b.x } + b.width;
            const auto bottom = Coordinate_t{ b.y } + b.height;
            GridLayout::st_Checked(right);
            GridLayout::st_Checked(bottom);
            if (!a.width || !a.height) {
                return b;
            }
            const int left = std::min(a.x, b.x);
            const int top = std::min(a.y, b.y);
            return {
                left,
                top,
                GridLayout::st_Checked(std::max(Coordinate_t{ a.x } + a.width, right) - left),
                GridLayout::st_Checked(std::max(Coordinate_t{ a.y } + a.height, bottom) - top),
            };
        }

        static bool st_Intersects(GridArea a, GridArea b) {
            return a.x < Coordinate_t{ b.x } + b.width && b.x < Coordinate_t{ a.x } + a.width
                && a.y < Coordinate_t{ b.y } + b.height && b.y < Coordinate_t{ a.y } + a.height;
        }

        static GridArea st_Validate(const Group_t& group) {
            if (group.items.empty()) {
                throw std::invalid_argument("Empty grid group");
            }
            GridArea bounds{};
            for (auto item = group.items.begin(); item != group.items.end(); ++item) {
                const auto area = item->region.bounds;
                if (area.width <= 0 || area.height <= 0) {
                    throw std::invalid_argument("Invalid region size");
                }
                for (auto previous = group.items.begin(); previous != item; ++previous) {
                    if (previous->id == item->id || GridLayout::st_Intersects(previous->region.bounds, area)) {
                        throw std::invalid_argument("Duplicate or overlapping group region");
                    }
                }
                bounds = GridLayout::st_Union(bounds, area);
            }
            return bounds;
        }

        static Coordinate_t st_Clearance(int direction, int start, int size, int obstacle, int extent) {
            return direction > 0 ? Coordinate_t{ obstacle } + extent - start : Coordinate_t{ start } + size - obstacle;
        }

        GroupKey Place(Group_t& group, GridPoint point, GridArea bounds, int dx, int dy) {
            // Allocate one key for all regions of this instance.
            GroupKey key{ group.id };
            for (const auto& entry : this->layout.entries) {
                if (entry.key && entry.key->group.id == group.id) {
                    if (entry.key->group.occurrence == std::numeric_limits<std::uint64_t>::max()) {
                        throw std::overflow_error("Grid group occurrence overflow");
                    }
                    key.occurrence = std::max(key.occurrence, entry.key->group.occurrence + 1);
                }
            }

            // Test individual rectangles so holes in a group remain usable.
            const auto translated = [&](GridArea area) {
                area.x = GridLayout::st_Checked(Coordinate_t{ point.x } + area.x - bounds.x);
                area.y = GridLayout::st_Checked(Coordinate_t{ point.y } + area.y - bounds.y);
                return area;
            };
            for (;;) {
                Coordinate_t shift = 0;
                for (const auto& item : group.items) {
                    const auto area = translated(item.region.bounds);
                    for (const auto& entry : this->layout.entries) {
                        const auto& occupied = entry.region.bounds;
                        if (!GridLayout::st_Intersects(area, occupied)) {
                            continue;
                        }
                        if (!dx && !dy) {
                            throw std::invalid_argument("Grid placement overlaps another region");
                        }
                        const auto distance = dx
                            ? GridLayout::st_Clearance(dx, area.x, area.width, occupied.x, occupied.width)
                            : GridLayout::st_Clearance(dy, area.y, area.height, occupied.y, occupied.height);
                        shift = std::max(shift, distance);
                    }
                }
                if (!shift) {
                    break;
                }
                point.x = GridLayout::st_Checked(point.x + dx * shift);
                point.y = GridLayout::st_Checked(point.y + dy * shift);
            }

            // Commit only after the entire group fits.
            const auto content = GridLayout::st_Union(this->layout.contentBounds, translated(bounds));
            const auto grid = GridLayout::st_Union(this->layout.gridBounds, content);
            this->layout.entries.reserve(this->layout.entries.size() + group.items.size());
            for (auto& item : group.items) {
                item.region.bounds = translated(item.region.bounds);
                this->layout.entries.push_back({ std::move(item.region), RegionKey{ key, item.id } });
            }
            this->layout.contentBounds = content;
            this->layout.gridBounds = grid;
            return key;
        }
    };
}