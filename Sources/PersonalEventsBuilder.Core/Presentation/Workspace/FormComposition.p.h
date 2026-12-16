#pragma once
#include "FormFields.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form::composition {
    inline constexpr auto primaryRow = form::row<
        fields::rank,
        fields::name,
        fields::taxId,
        fields::positionCode,
        fields::positionTitle,
        fields::reportRank,
        fields::reportName,
        fields::reportPositionCode,
        fields::incomingNumber,
        fields::incomingDate,
        fields::documentType,
        fields::documentNumber,
        fields::documentDate
    >();
    inline constexpr auto primary = form::resolve(enums::GroupId::Form, primaryRow);

    inline constexpr auto documentAnchor = form::anchor({ enums::GroupId::Form }, enums::RegionId::FieldDocumentType);
    inline constexpr std::array buttons{
        form::Button{
            enums::GroupId::FormBtnDocument,
            enums::RegionId::FieldBtnAddDocument,
            { documentAnchor, enums::GridDirection::Above },
        },
    };

    inline constexpr auto extensions = form::extensions(
        form::left(
            enums::GroupId::FormHospital,
            form::row<fields::hospital, fields::hospitalShortName>()
        ),
        form::left(enums::GroupId::FormEventPlace, form::row<fields::eventPlace>()),
        form::right(enums::GroupId::FormArrivalDate, form::row<fields::arrivalDate>()),
        form::right(enums::GroupId::FormDepartureDate, form::row<fields::departureDate>()),
        form::right(enums::GroupId::FormDepartureTerm, form::row<fields::departureTerm>()),
        form::right(enums::GroupId::FormStatusChangeDate, form::row<fields::statusChangeDate>()),
        form::below(
            enums::GroupId::FormExDocument,
            documentAnchor,
            form::row<fields::documentType, fields::documentNumber, fields::documentDate>()
        )
    );
    inline constexpr auto extensionViews = extensions.Views();
}