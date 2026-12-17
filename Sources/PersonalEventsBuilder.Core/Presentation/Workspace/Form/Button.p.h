#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Forms/FormModel.h"

#include "../../Grid/GridPlacement.p.h"
#include "../../Grid/GridGroup.p.h"
#include "../Geometry/WorkspaceGeometry.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form {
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
            const auto style = geometry::workspace.Resolve(geometry::Context{ enums::Element::Button, groupId, regionId });
            this->bounds = { 0, 0, style.width.value(), style.height.value() };
        }

        grid::GridGroup<forms::FormRegionData_t> CreateGroup() const {
            return {
                .id = this->groupId,
                .items = {{
                    .id = this->regionId,
                    .region = {
                        .bounds = this->bounds,
                        .data = forms::FormButtonData{ this->regionId },
                    },
                }},
            };
        }
    };
}