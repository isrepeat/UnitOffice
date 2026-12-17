#pragma once
#include "../Presentation/Workspace/Form/FormCompositor.p.h"
#include "../Presentation/Workspace/Form/Button.p.h"

#include "EventFields.p.h"
#include "Personnel.p.h"
#include "Hospitals.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form::composition {
    inline constexpr auto primaryRow = FormCompositor::st_Row<
        definitions::personnel::fields::rank,
        definitions::personnel::fields::name,
        definitions::personnel::fields::taxId,
        definitions::personnel::fields::positionCode,
        definitions::personnel::fields::positionTitle,
        definitions::personnel::fields::reportRank,
        definitions::personnel::fields::reportName,
        definitions::personnel::fields::reportPositionCode,
        definitions::personnel::fields::incomingNumber,
        definitions::personnel::fields::incomingDate,
        definitions::event::fields::documentType,
        definitions::event::fields::documentNumber,
        definitions::event::fields::documentDate
    >();
    inline constexpr auto primary = FormCompositor::st_Resolve(enums::GroupId::Form, primaryRow);

    inline constexpr auto documentAnchor = FormCompositor::st_Anchor(
        { enums::GroupId::Form },
        enums::RegionId::FieldDocumentType
    );
    inline constexpr std::array buttons{
        form::Button{
            enums::GroupId::FormBtnDocument,
            enums::RegionId::FieldBtnAddDocument,
            { documentAnchor, enums::GridDirection::Above },
        },
    };

    inline constexpr auto extensions = FormCompositor::st_Extensions(
        FormCompositor::st_Left(
            enums::GroupId::FormHospital,
            FormCompositor::st_Row<
                definitions::hospitals::fields::hospital,
                definitions::hospitals::fields::hospitalShortName
            >()
        ),
        FormCompositor::st_Left(
            enums::GroupId::FormEventPlace,
            FormCompositor::st_Row<definitions::event::fields::eventPlace>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormArrivalDate,
            FormCompositor::st_Row<definitions::event::fields::arrivalDate>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormDepartureDate,
            FormCompositor::st_Row<definitions::event::fields::departureDate>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormDepartureTerm,
            FormCompositor::st_Row<definitions::event::fields::departureTerm>()
        ),
        FormCompositor::st_Right(
            enums::GroupId::FormStatusChangeDate,
            FormCompositor::st_Row<definitions::event::fields::statusChangeDate>()
        ),
        FormCompositor::st_Below(
            enums::GroupId::FormExDocument,
            documentAnchor,
            FormCompositor::st_Row<
                definitions::event::fields::documentType,
                definitions::event::fields::documentNumber,
                definitions::event::fields::documentDate
            >()
        )
    );
    inline constexpr auto extensionViews = extensions.Views();
}