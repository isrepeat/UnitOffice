#pragma once
#include "../../Definitions/Personnel.p.h"
#include "../../Definitions/Event.p.h"
#include "../Form/FormCompositor.p.h"
#include "../FormStyles.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct FormComposition {
        static constexpr grid::GridArea formBounds{
            .x = -3,
            .y = 0,
            .width = 18,
            .height = style::StyleTraits<form::FormFieldLayoutDesc>::defaults.height.value(),
        };

        static constexpr auto primaryRow = form::FormCompositor::st_Row<
            definitions::Personnel::Layouts::rank,
            definitions::Personnel::Layouts::name,
            definitions::Personnel::Layouts::taxId,
            definitions::Personnel::Layouts::positionCode,
            definitions::Personnel::Layouts::positionTitle,
            definitions::Personnel::Layouts::reportRank,
            definitions::Personnel::Layouts::reportName,
            definitions::Personnel::Layouts::reportPositionCode,
            definitions::Personnel::Layouts::incomingNumber,
            definitions::Personnel::Layouts::incomingDate,
            definitions::Event::Layouts::documentType,
            definitions::Event::Layouts::documentNumber,
            definitions::Event::Layouts::documentDate
        >();
        static constexpr auto primary = form::FormCompositor::st_Resolve(primaryRow);

        static constexpr auto documentAnchor = form::FormCompositor::st_Anchor(
            { enums::GroupId::Form },
            enums::RegionId::FieldDocumentType
        );
        static constexpr std::array buttonDescs{
            form::FormButtonLayoutDesc{
                enums::GroupId::FormBtnDocument,
                enums::RegionId::FieldBtnAddDocument,
                { documentAnchor, enums::GridDirection::Above },
            },
        };

        static constexpr auto buttons = form::FormCompositor::st_Resolve(buttonDescs);

        static constexpr auto extensions = form::FormCompositor::st_Extensions(
            form::FormCompositor::st_Left(
                enums::GroupId::FormEventPlace,
                form::FormCompositor::st_Row<definitions::Event::Layouts::eventPlace>()
            ),
            form::FormCompositor::st_Right(
                enums::GroupId::FormArrivalDate,
                form::FormCompositor::st_Row<definitions::Event::Layouts::arrivalDate>()
            ),
            form::FormCompositor::st_Right(
                enums::GroupId::FormDepartureDate,
                form::FormCompositor::st_Row<definitions::Event::Layouts::departureDate>()
            ),
            form::FormCompositor::st_Right(
                enums::GroupId::FormDepartureTerm,
                form::FormCompositor::st_Row<definitions::Event::Layouts::departureTerm>()
            ),
            form::FormCompositor::st_Right(
                enums::GroupId::FormStatusChangeDate,
                form::FormCompositor::st_Row<definitions::Event::Layouts::statusChangeDate>()
            ),
            form::FormCompositor::st_Below(
                enums::GroupId::FormExDocument,
                documentAnchor,
                form::FormCompositor::st_Row<
                    definitions::Event::Layouts::documentType,
                    definitions::Event::Layouts::documentNumber,
                    definitions::Event::Layouts::documentDate
                >()
            )
        );
        static constexpr auto extensionViews = extensions.Views();
    };
}