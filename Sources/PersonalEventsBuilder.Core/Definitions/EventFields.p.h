#pragma once
#include "../Presentation/Workspace/FormDescription.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::event {
    namespace form = presentation::workspace::form;

    namespace fields {
        inline constexpr form::FieldSpec documentType{
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
        };
        inline constexpr form::FieldSpec documentNumber{
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
        };
        inline constexpr form::FieldSpec documentDate{
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
        };
        inline constexpr form::FieldSpec eventPlace{
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
        };
        inline constexpr form::FieldSpec arrivalDate{
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
        };
        inline constexpr form::FieldSpec departureDate{
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
        };
        inline constexpr form::FieldSpec departureTerm{
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
        };
        inline constexpr form::FieldSpec statusChangeDate{
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
        };
    }
}