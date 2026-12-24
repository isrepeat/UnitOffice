#pragma once
#include "../../Form/FormButtonLayoutDesc.p.h"
#include "../../../Definitions/StyleTraitsSpecializations.p.h"
#include "../../../Definitions/Personnel.p.h"
#include "../../../Definitions/Event.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Grid/GridCompositor.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/GroupId.h"

#include <cstddef>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct FormComposition {
        static constexpr framework::grid::GridArea formBounds{
            .x = -3,
            .y = 0,
            .width = 18,
            .height = framework::style::StyleTraits<form::FormFieldLayoutDesc>::defaults.height.value(),
        };

        static constexpr auto primary = framework::grid::GridCompositor::st_Row(
            definitions::Personnel::Fields::rank,
            definitions::Personnel::Fields::name,
            definitions::Personnel::Fields::taxId,
            definitions::Personnel::Fields::positionCode,
            definitions::Personnel::Fields::positionTitle,
            definitions::Personnel::Fields::reportRank,
            definitions::Personnel::Fields::reportName,
            definitions::Personnel::Fields::reportPositionCode,
            definitions::Personnel::Fields::incomingNumber,
            definitions::Personnel::Fields::incomingDate,
            definitions::Event::Fields::documentType,
            definitions::Event::Fields::documentNumber,
            definitions::Event::Fields::documentDate
        );

        static constexpr auto documentAnchor = primary[definitions::Event::Fields::documentType];
        static constexpr form::FormButtonLayoutDesc addDocument{
            .regionId = enums::RegionId::FieldBtnAddDocument,
        };

        static constexpr auto document = framework::grid::GridCompositor::st_Row(
            definitions::Event::Fields::documentType,
            definitions::Event::Fields::documentNumber,
            definitions::Event::Fields::documentDate
        );

        static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            formBounds,
            framework::grid::GridCompositor::st_Primary(enums::GroupId::Form, primary),
            framework::grid::GridCompositor::st_Left(enums::GroupId::FormEventPlace, definitions::Event::Fields::eventPlace),
            framework::grid::GridCompositor::st_Right(enums::GroupId::FormArrivalDate, definitions::Event::Fields::arrivalDate),
            framework::grid::GridCompositor::st_Right(enums::GroupId::FormDepartureDate, definitions::Event::Fields::departureDate),
            framework::grid::GridCompositor::st_Right(enums::GroupId::FormDepartureTerm, definitions::Event::Fields::departureTerm),
            framework::grid::GridCompositor::st_Right(enums::GroupId::FormStatusChangeDate, definitions::Event::Fields::statusChangeDate),
            framework::grid::GridCompositor::st_Above(enums::GroupId::FormBtnDocument, addDocument, documentAnchor),
            framework::grid::GridCompositor::st_Below(enums::GroupId::FormExDocument, document, documentAnchor)
        );

        static constexpr bool HasUniqueRegionIds(const auto& group) {
            const auto& regions = group.gridRegionComposition.regions;
            for (std::size_t i = 0; i < regions.size(); ++i) {
                for (std::size_t j = 0; j < i; ++j) {
                    if (regions[i].content->regionId == regions[j].content->regionId) {
                        return false;
                    }
                }
            }
            return true;
        }
    };

    // Одинаковые поля допустимы в разных группах, но не дважды в одной.
    static_assert(std::apply(
        [](const auto&... groups) {
            return (FormComposition::HasUniqueRegionIds(groups) && ...);
        },
        FormComposition::composition.groups
    ));
}