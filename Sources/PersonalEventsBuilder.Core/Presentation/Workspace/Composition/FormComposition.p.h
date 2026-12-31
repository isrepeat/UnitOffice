#pragma once
#include "../../Form/FormButtonLayoutDesc.p.h"
#include "../../../Definitions/Composition.p.h"
#include "../../../Definitions/Event.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <algorithm>
#include <vector>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct FormComposition {
        static constexpr int fieldHeight = 3;
        static constexpr framework::grid::geometry::GridArea formBounds{
            .x = -3,
            .y = 0,
            .width = 18,
            .height = fieldHeight,
        };

        static constexpr auto primary = framework::grid::GridCompositor::st_HorizontalStack(
            definitions::Composition::Form_t::Fields::rank.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::name.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::taxId.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::positionCode.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::positionTitle.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::reportRank.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::reportName.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::reportPositionCode.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::incomingNumber.Size(1, fieldHeight),
            definitions::Composition::Form_t::Fields::incomingDate.Size(1, fieldHeight),
            definitions::Event::Fields::documentType.Size(1, fieldHeight),
            definitions::Event::Fields::documentNumber.Size(1, fieldHeight),
            definitions::Event::Fields::documentDate.Size(1, fieldHeight)
        );

        static constexpr auto documentAnchor = primary.GetArea(definitions::Event::Fields::documentType);
        static constexpr form::FormButtonLayoutDesc addDocument{
            .regionId = enums::RegionId::FieldBtnAddDocument,
        };

        static constexpr auto button = framework::grid::GridCompositor::st_HorizontalStack(
            addDocument.Size(1, 1)
        );

        static constexpr auto document = framework::grid::GridCompositor::st_HorizontalStack(
            definitions::Event::Fields::documentType.Size(1, fieldHeight),
            definitions::Event::Fields::documentNumber.Size(1, fieldHeight),
            definitions::Event::Fields::documentDate.Size(1, fieldHeight)
        );

        static constexpr auto hospital = framework::grid::GridCompositor::st_HorizontalStack(
            definitions::Event::Fields::hospital.Size(1, fieldHeight),
            definitions::Event::Fields::hospitalShortName.Size(1, fieldHeight)
        );

        static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            formBounds,
            framework::grid::GridCompositor::st_Primary(enums::GroupId::Form, primary),
            framework::grid::GridCompositor::st_Left(enums::GroupId::FormHospital, hospital),
            framework::grid::GridCompositor::st_Left(
                enums::GroupId::FormEventPlace,
                definitions::Event::Fields::eventPlace.Size(1, fieldHeight)
            ),
            framework::grid::GridCompositor::st_Right(
                enums::GroupId::FormArrivalDate,
                definitions::Event::Fields::arrivalDate.Size(1, fieldHeight)
            ),
            framework::grid::GridCompositor::st_Right(
                enums::GroupId::FormDepartureDate,
                definitions::Event::Fields::departureDate.Size(1, fieldHeight)
            ),
            framework::grid::GridCompositor::st_Right(
                enums::GroupId::FormDepartureTerm,
                definitions::Event::Fields::departureTerm.Size(1, fieldHeight)
            ),
            framework::grid::GridCompositor::st_Right(
                enums::GroupId::FormStatusChangeDate,
                definitions::Event::Fields::statusChangeDate.Size(1, fieldHeight)
            ),
            framework::grid::GridCompositor::st_Above(enums::GroupId::FormBtnDocument, button, documentAnchor),
            framework::grid::GridCompositor::st_Below(enums::GroupId::FormExDocument, document, documentAnchor)
        );

        static constexpr bool HasUniqueRegionIds(const auto& group) {
            std::vector<enums::RegionId> ids;
            group.composition.VisitElements([&](const auto& element) {
                ids.push_back(element.regionId);
            });
            std::ranges::sort(ids);
            return std::ranges::adjacent_find(ids) == ids.end();
        }

        static constexpr bool HasUniqueGroupRegionIds() {
            return std::apply(
                [](const auto&... groups) {
                    return (FormComposition::HasUniqueRegionIds(groups) && ...);
                },
                composition.groups
            );
        }
    };

    // Одинаковые поля допустимы в разных группах, но не дважды в одной.
    static_assert(FormComposition::HasUniqueGroupRegionIds());
}