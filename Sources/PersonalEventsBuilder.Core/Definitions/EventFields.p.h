#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::event {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr data::FieldDesc<std::wstring> documentType{};
        inline constexpr data::FieldDesc<std::wstring> documentNumber{};
        inline constexpr data::FieldDesc<std::wstring> documentDate{};
        inline constexpr data::FieldDesc<std::wstring> eventPlace{};
        inline constexpr data::FieldDesc<std::wstring> arrivalDate{};
        inline constexpr data::FieldDesc<std::wstring> departureDate{};
        inline constexpr data::FieldDesc<std::wstring> departureTerm{};
        inline constexpr data::FieldDesc<std::wstring> statusChangeDate{};
    }

    namespace layouts {
        inline constexpr form::FormFieldLayoutDesc documentType{
            .fieldDesc = fields::documentType,
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
        };
        inline constexpr form::FormFieldLayoutDesc documentNumber{
            .fieldDesc = fields::documentNumber,
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
        };
        inline constexpr form::FormFieldLayoutDesc documentDate{
            .fieldDesc = fields::documentDate,
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
        };
        inline constexpr form::FormFieldLayoutDesc eventPlace{
            .fieldDesc = fields::eventPlace,
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
        };
        inline constexpr form::FormFieldLayoutDesc arrivalDate{
            .fieldDesc = fields::arrivalDate,
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
        };
        inline constexpr form::FormFieldLayoutDesc departureDate{
            .fieldDesc = fields::departureDate,
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
        };
        inline constexpr form::FormFieldLayoutDesc departureTerm{
            .fieldDesc = fields::departureTerm,
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
        };
        inline constexpr form::FormFieldLayoutDesc statusChangeDate{
            .fieldDesc = fields::statusChangeDate,
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
        };
    }
}