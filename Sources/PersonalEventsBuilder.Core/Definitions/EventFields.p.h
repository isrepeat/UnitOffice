#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::event {
    namespace form = presentation::form;

    namespace layouts {
        inline constexpr form::FormFieldLayoutDesc documentType{
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
        };
        inline constexpr form::FormFieldLayoutDesc documentNumber{
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
        };
        inline constexpr form::FormFieldLayoutDesc documentDate{
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
        };
        inline constexpr form::FormFieldLayoutDesc eventPlace{
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
        };
        inline constexpr form::FormFieldLayoutDesc arrivalDate{
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
        };
        inline constexpr form::FormFieldLayoutDesc departureDate{
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
        };
        inline constexpr form::FormFieldLayoutDesc departureTerm{
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
        };
        inline constexpr form::FormFieldLayoutDesc statusChangeDate{
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
        };
    }
}