#pragma once
#include "../../Grid/Geometry/Selector.p.h"

#include "Context.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::geometry {
    class WorkspaceSelector {
    public:
        WorkspaceSelector() = delete;

        template<enums::Element Value>
        static consteval auto st_Type() {
            return grid::geometry::Selector{ [](const Context& context) {
                return context.element == Value;
            } };
        }

        template<enums::GroupId Value>
        static consteval auto st_Group() {
            return grid::geometry::Selector{ [](const Context& context) {
                return context.groupId == Value;
            } };
        }

        template<enums::RegionId Value>
        static consteval auto st_Region() {
            return grid::geometry::Selector{ [](const Context& context) {
                return context.regionId == Value;
            } };
        }
    };
}