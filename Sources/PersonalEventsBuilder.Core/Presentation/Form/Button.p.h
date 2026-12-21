#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/WorkspaceLayout.h"

#include "../Grid/GridPlacement.p.h"
#include "../Grid/GridGroup.p.h"

#include "Geometry/FormGeometry.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::form {
    struct Button {
        enums::GroupId groupId;
        enums::RegionId regionId;
        grid::GridPlacement gridPlacement;
        grid::GridArea bounds;

        consteval Button(enums::GroupId groupId, enums::RegionId regionId, grid::GridPlacement gridPlacement)
            : groupId{ groupId }
            , regionId{ regionId }
            , gridPlacement{ gridPlacement }
            , bounds{} {
            const auto style = geometry::styleSheet.Resolve(geometry::Context{ enums::Element::Button, groupId, regionId });
            this->bounds = { 0, 0, style.width.value(), style.height.value() };
        }

        grid::GridGroup<workspace::RegionContent_t> CreateGroup() const {
            return {
                .id = this->groupId,
                .items = {{
                    .id = this->regionId,
                    .region = {
                        .bounds = this->bounds,
                        .content = FormButtonData{ this->regionId },
                    },
                }},
            };
        }
    };
}