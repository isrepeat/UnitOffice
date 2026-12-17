#pragma once
#include "EventFields.p.h"
#include "Personnel.p.h"
#include "Hospitals.p.h"

#include <array>

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form::composition {
    inline constexpr auto primaryRow = form::row<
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
    inline constexpr auto primary = form::resolve(enums::GroupId::Form, primaryRow);

    inline constexpr auto documentAnchor = form::anchor(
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

    inline constexpr auto extensions = form::extensions(
        form::left(
            enums::GroupId::FormHospital,
            form::row<
                definitions::hospitals::fields::hospital,
                definitions::hospitals::fields::hospitalShortName
            >()
        ),
        form::left(
            enums::GroupId::FormEventPlace,
            form::row<definitions::event::fields::eventPlace>()
        ),
        form::right(
            enums::GroupId::FormArrivalDate,
            form::row<definitions::event::fields::arrivalDate>()
        ),
        form::right(
            enums::GroupId::FormDepartureDate,
            form::row<definitions::event::fields::departureDate>()
        ),
        form::right(
            enums::GroupId::FormDepartureTerm,
            form::row<definitions::event::fields::departureTerm>()
        ),
        form::right(
            enums::GroupId::FormStatusChangeDate,
            form::row<definitions::event::fields::statusChangeDate>()
        ),
        form::below(
            enums::GroupId::FormExDocument,
            documentAnchor,
            form::row<
                definitions::event::fields::documentType,
                definitions::event::fields::documentNumber,
                definitions::event::fields::documentDate
            >()
        )
    );
    inline constexpr auto extensionViews = extensions.Views();
}