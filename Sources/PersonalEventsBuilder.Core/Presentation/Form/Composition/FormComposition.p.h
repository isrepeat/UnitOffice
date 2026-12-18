#pragma once
#include "../../../Definitions/EventFields.p.h"
#include "../../../Definitions/Personnel.p.h"
#include "../../../Definitions/Hospitals.p.h"
#include "../FormCompositor.p.h"
#include "../Button.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::form::composition {
    inline constexpr auto primaryRow = FormCompositor::st_Row<
        definitions::personnel::layouts::rank,
        definitions::personnel::layouts::name,
        definitions::personnel::layouts::taxId,
        definitions::personnel::layouts::positionCode,
        definitions::personnel::layouts::positionTitle,
        definitions::personnel::layouts::reportRank,
        definitions::personnel::layouts::reportName,
        definitions::personnel::layouts::reportPositionCode,
        definitions::personnel::layouts::incomingNumber,
        definitions::personnel::layouts::incomingDate,
        definitions::event::layouts::documentType,
        definitions::event::layouts::documentNumber,
        definitions::event::layouts::documentDate
    >();
    inline constexpr auto primary = FormCompositor::st_Resolve(enums::GroupId::Form, primaryRow);

    inline constexpr auto documentAnchor = FormCompositor::st_Anchor(
        { enums::GroupId::Form },
        enums::RegionId::FieldDocumentType
    );
    inline constexpr std::array buttons{
        Button{
            enums::GroupId::FormBtnDocument,
            enums::RegionId::FieldBtnAddDocument,
            { documentAnchor, enums::GridDirection::Above },
        },
    };

    inline constexpr auto extensions = FormCompositor::st_Extensions(
        FormCompositor::st_Left(
            enums::GroupId::FormHospital,
            FormCompositor::st_Row<
                definitions::hospitals::layouts::hospital,
                definitions::hospitals::layouts::hospitalShortName
            >()
        ),
        FormCompositor::st_Left(
            enums::GroupId::FormEventPlace,
            FormCompositor::st_Row<definitions::event::layouts::eventPlace>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormArrivalDate,
            FormCompositor::st_Row<definitions::event::layouts::arrivalDate>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormDepartureDate,
            FormCompositor::st_Row<definitions::event::layouts::departureDate>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormDepartureTerm,
            FormCompositor::st_Row<definitions::event::layouts::departureTerm>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormStatusChangeDate,
            FormCompositor::st_Row<definitions::event::layouts::statusChangeDate>()
        ),
        FormCompositor::st_Below(
            enums::GroupId::FormExDocument,
            documentAnchor,
            FormCompositor::st_Row<
                definitions::event::layouts::documentType,
                definitions::event::layouts::documentNumber,
                definitions::event::layouts::documentDate
            >()
        )
    );
    inline constexpr auto extensionViews = extensions.Views();
}