#pragma once
#include "Extension.p.h"

#include <cstddef>
#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
    template<std::size_t Size>
    struct Group {
        enums::Placement placement;
        enums::GroupId groupId;
        std::array<Field, Size> fields;
        std::optional<grid::RegionKey> anchor;

        constexpr Extension View() const & {
            return {
                .placement = this->placement,
                .groupId = this->groupId,
                .fields = this->fields,
                .anchor = this->anchor,
            };
        }
    };
}