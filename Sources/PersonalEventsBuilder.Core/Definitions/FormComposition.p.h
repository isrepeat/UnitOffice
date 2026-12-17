#pragma once
#include "../Presentation/Workspace/Form/FormDescription.p.h"
#include "../Presentation/Workspace/Form/Button.p.h"

#include "EventFields.p.h"
#include "Personnel.p.h"
#include "Hospitals.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form::composition {
    inline constexpr auto primaryRow = FormDescription::st_Row<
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
    inline constexpr auto primary = FormDescription::st_Resolve(enums::GroupId::Form, primaryRow);

    inline constexpr auto documentAnchor = FormDescription::st_Anchor(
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

    inline constexpr auto extensions = FormDescription::st_Extensions(
        FormDescription::st_Left(
            enums::GroupId::FormHospital,
            FormDescription::st_Row<
                definitions::hospitals::fields::hospital,
                definitions::hospitals::fields::hospitalShortName
            >()
        ),
        FormDescription::st_Left(
            enums::GroupId::FormEventPlace,
            FormDescription::st_Row<definitions::event::fields::eventPlace>()
        ),
        FormDescription::st_Right(
            enums::GroupId::FormArrivalDate,
            FormDescription::st_Row<definitions::event::fields::arrivalDate>()
        ),
        FormDescription::st_Right(
            enums::GroupId::FormDepartureDate,
            FormDescription::st_Row<definitions::event::fields::departureDate>()
        ),
        FormDescription::st_Right(
            enums::GroupId::FormDepartureTerm,
            FormDescription::st_Row<definitions::event::fields::departureTerm>()
        ),
        FormDescription::st_Right(
            enums::GroupId::FormStatusChangeDate,
            FormDescription::st_Row<definitions::event::fields::statusChangeDate>()
        ),
        FormDescription::st_Below(
            enums::GroupId::FormExDocument,
            documentAnchor,
            FormDescription::st_Row<
                definitions::event::fields::documentType,
                definitions::event::fields::documentNumber,
                definitions::event::fields::documentDate
            >()
        )
    );
    inline constexpr auto extensionViews = extensions.Views();
}