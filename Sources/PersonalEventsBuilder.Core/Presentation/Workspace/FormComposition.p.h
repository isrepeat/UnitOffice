#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Grid/GridCompositor.h"

#include "../../Definitions/StyleTraitsSpecializations.p.h"
#include "../../Definitions/Personnel.p.h"
#include "../../Definitions/Event.p.h"
#include "../Form/Extension.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct FormComposition {
        static constexpr grid::GridArea formBounds{
            .x = -3,
            .y = 0,
            .width = 18,
            .height = style::StyleTraits<form::FormFieldLayoutDesc>::defaults.height.value(),
        };

        static constexpr auto primary = grid::GridCompositor::st_Row(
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
            .groupId = enums::GroupId::FormBtnDocument,
            .regionId = enums::RegionId::FieldBtnAddDocument,
            .anchor = documentAnchor,
            .direction = enums::GridDirection::Above,
        };
        static constexpr auto buttons = grid::GridCompositor::st_Row(addDocument);

        static constexpr auto eventPlace = grid::GridCompositor::st_Row(definitions::Event::Fields::eventPlace);
        static constexpr auto arrivalDate = grid::GridCompositor::st_Row(definitions::Event::Fields::arrivalDate);
        static constexpr auto departureDate = grid::GridCompositor::st_Row(definitions::Event::Fields::departureDate);
        static constexpr auto departureTerm = grid::GridCompositor::st_Row(definitions::Event::Fields::departureTerm);
        static constexpr auto statusChangeDate = grid::GridCompositor::st_Row(definitions::Event::Fields::statusChangeDate);
        static constexpr auto document = grid::GridCompositor::st_Row(
            definitions::Event::Fields::documentType,
            definitions::Event::Fields::documentNumber,
            definitions::Event::Fields::documentDate
        );

        static constexpr std::array extensions{
            form::Extension{ enums::Placement::Left, enums::GroupId::FormEventPlace, eventPlace.regions },
            form::Extension{ enums::Placement::Right, enums::GroupId::FormArrivalDate, arrivalDate.regions },
            form::Extension{ enums::Placement::Right, enums::GroupId::FormDepartureDate, departureDate.regions },
            form::Extension{ enums::Placement::Right, enums::GroupId::FormDepartureTerm, departureTerm.regions },
            form::Extension{ enums::Placement::Right, enums::GroupId::FormStatusChangeDate, statusChangeDate.regions },
            form::Extension{ enums::Placement::Below, enums::GroupId::FormExDocument, document.regions, documentAnchor },
        };
    };
}