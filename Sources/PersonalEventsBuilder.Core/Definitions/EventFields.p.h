#pragma once
#include "../Presentation/Workspace/FormDescription.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::event {
    namespace form = presentation::workspace::form;

    namespace fields {
        inline constexpr form::FieldSpec documentType{
            .regionId = enums::RegionId::FieldDocumentType,
            .caption = L"Tr_Field_document_type",
            .value = refl::Path{ &model::Document::type },
            .candidate = form::CandidateSpec{
                .caption = L"Tr_CandidateColumnDocumentType",
            },
        };
        inline constexpr form::FieldSpec documentNumber{
            .regionId = enums::RegionId::FieldDocumentNumber,
            .caption = L"Tr_Field_number",
            .value = refl::Path{ &model::Document::number },
        };
        inline constexpr form::FieldSpec documentDate{
            .regionId = enums::RegionId::FieldDocumentDate,
            .caption = L"Tr_Field_date",
            .value = refl::Path{ &model::Document::date },
        };
        inline constexpr form::FieldSpec eventPlace{
            .regionId = enums::RegionId::FieldEventPlace,
            .caption = L"Tr_Field_event_place",
            .value = refl::Path{ &model::EventDraft::place },
            .candidate = form::CandidateSpec{
                .caption = L"Tr_CandidateColumnEventPlace",
            },
        };
        inline constexpr form::FieldSpec arrivalDate{
            .regionId = enums::RegionId::FieldArrivalDate,
            .caption = L"Tr_Field_arrival_date",
            .value = refl::Path{ &model::EventDraft::eventDate },
            .candidate = form::CandidateSpec{
                .caption = L"Tr_CandidateColumnArrivalDate",
            },
        };
        inline constexpr form::FieldSpec departureDate{
            .regionId = enums::RegionId::FieldDepartureDate,
            .caption = L"Tr_Field_departure_date",
            .value = refl::Path{ &model::EventDraft::eventDate },
        };
        inline constexpr form::FieldSpec departureTerm{
            .regionId = enums::RegionId::FieldDepartureTerm,
            .caption = L"Tr_Field_departure_term",
            .value = refl::Path{ &model::EventDraft::duration },
            .candidate = form::CandidateSpec{
                .caption = L"Tr_CandidateColumnDepartureTerm",
            },
        };
        inline constexpr form::FieldSpec statusChangeDate{
            .regionId = enums::RegionId::FieldStatusChangeDate,
            .caption = L"Tr_Field_status_changeDate",
            .value = refl::Path{ &model::EventDraft::eventDate },
        };
    }
}