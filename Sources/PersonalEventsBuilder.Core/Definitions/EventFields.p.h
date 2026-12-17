#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FieldDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::event {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr form::FieldDesc documentType{
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
        };
        inline constexpr form::FieldDesc documentNumber{
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
        };
        inline constexpr form::FieldDesc documentDate{
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
        };
        inline constexpr form::FieldDesc eventPlace{
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
        };
        inline constexpr form::FieldDesc arrivalDate{
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
        };
        inline constexpr form::FieldDesc departureDate{
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
        };
        inline constexpr form::FieldDesc departureTerm{
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
        };
        inline constexpr form::FieldDesc statusChangeDate{
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
        };
    }
}