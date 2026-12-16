#pragma once
#include <UnitOffice/Reflaction.Core/Path.h>

#include "FormDescription.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::form::fields {
    namespace refl = unitoffice::reflaction::core;

    inline constexpr refl::Path personPath{ &model::EventDraft::person };
    inline constexpr refl::Path reportPath{ &model::EventDraft::report };
    inline constexpr auto authorPath = reportPath / &model::Report::author;
    inline constexpr refl::Path hospitalPath{ &model::EventDraft::hospital };

    inline constexpr form::FieldSpec rank{
        .regionId = enums::RegionId::FieldRank,
        .caption = L"Tr_Field_person_rank",
        .value = personPath / &model::Person::rank,
        .candidate = {
            .value = &CandidateRecord::rank,
            .group = enums::CandidateGroup::Person,
        },
    };
    inline constexpr form::FieldSpec name{
        .regionId = enums::RegionId::FieldName,
        .caption = L"Tr_Field_person_fullName",
        .value = personPath / &model::Person::fullName,
        .candidate = {
            .value = &CandidateRecord::name,
            .caption = L"Tr_CandidateColumnName",
            .group = enums::CandidateGroup::Person,
            .search = true,
        },
    };
    inline constexpr form::FieldSpec taxId{
        .regionId = enums::RegionId::FieldTaxId,
        .caption = L"Tr_Field_person_taxId",
        .value = personPath / &model::Person::taxId,
        .candidate = {
            .value = &CandidateRecord::taxId,
            .group = enums::CandidateGroup::Person,
        },
    };
    inline constexpr form::FieldSpec positionCode{
        .regionId = enums::RegionId::FieldPositionCode,
        .caption = L"Tr_Field_position_code",
        .value = personPath / &model::Person::positionCode,
        .candidate = {
            .value = &CandidateRecord::positionCode,
            .group = enums::CandidateGroup::Person,
        },
    };
    inline constexpr form::FieldSpec positionTitle{
        .regionId = enums::RegionId::FieldPositionTitle,
        .caption = L"Tr_Field_position_title",
        .value = personPath / &model::Person::positionTitle,
        .candidate = {
            .value = &CandidateRecord::positionTitle,
            .group = enums::CandidateGroup::Person,
        },
    };
    inline constexpr form::FieldSpec reportRank{
        .regionId = enums::RegionId::FieldReportRank,
        .caption = L"Tr_Field_report_rank",
        .value = authorPath / &model::Person::rank,
        .candidate = {
            .value = &CandidateRecord::rank,
            .group = enums::CandidateGroup::ReportAuthor,
        },
    };
    inline constexpr form::FieldSpec reportName{
        .regionId = enums::RegionId::FieldReportName,
        .caption = L"Tr_Field_report_fullName",
        .value = authorPath / &model::Person::fullName,
        .candidate = {
            .value = &CandidateRecord::name,
            .group = enums::CandidateGroup::ReportAuthor,
            .search = true,
        },
    };
    inline constexpr form::FieldSpec reportPositionCode{
        .regionId = enums::RegionId::FieldReportPositionCode,
        .caption = L"Tr_Field_report_positionCode",
        .value = authorPath / &model::Person::positionCode,
        .candidate = {
            .value = &CandidateRecord::positionCode,
            .group = enums::CandidateGroup::ReportAuthor,
        },
    };
    inline constexpr form::FieldSpec incomingNumber{
        .regionId = enums::RegionId::FieldIncomingNumber,
        .caption = L"Tr_Field_incoming_number",
        .value = reportPath / &model::Report::incomingNumber,
    };
    inline constexpr form::FieldSpec incomingDate{
        .regionId = enums::RegionId::FieldIncomingDate,
        .caption = L"Tr_Field_incoming_date",
        .value = reportPath / &model::Report::incomingDate,
    };
    inline constexpr form::FieldSpec documentType{
        .regionId = enums::RegionId::FieldDocumentType,
        .caption = L"Tr_Field_document_type",
        .value = refl::Path{ &model::Document::type },
        .candidate = {
            .value = &CandidateRecord::documentType,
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
    inline constexpr form::FieldSpec hospital{
        .regionId = enums::RegionId::FieldHospital,
        .caption = L"Tr_Field_hospital",
        .value = hospitalPath / &model::Hospital::name,
        .candidate = {
            .value = &CandidateRecord::sourcePlace,
            .group = enums::CandidateGroup::Hospital,
            .search = true,
        },
    };
    inline constexpr form::FieldSpec hospitalShortName{
        .regionId = enums::RegionId::FieldHospitalShortName,
        .caption = L"Tr_Field_hospital_shortName",
        .value = hospitalPath / &model::Hospital::shortName,
        .candidate = {
            .value = &CandidateRecord::sourcePlaceShortName,
            .group = enums::CandidateGroup::Hospital,
        },
    };
    inline constexpr form::FieldSpec eventPlace{
        .regionId = enums::RegionId::FieldEventPlace,
        .caption = L"Tr_Field_event_place",
        .value = refl::Path{ &model::EventDraft::place },
        .candidate = {
            .value = &CandidateRecord::eventPlace,
            .caption = L"Tr_CandidateColumnEventPlace",
        },
    };
    inline constexpr form::FieldSpec arrivalDate{
        .regionId = enums::RegionId::FieldArrivalDate,
        .caption = L"Tr_Field_arrival_date",
        .value = refl::Path{ &model::EventDraft::eventDate },
        .candidate = {
            .value = &CandidateRecord::arrivalDate,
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
        .candidate = {
            .value = &CandidateRecord::departureTerm,
            .caption = L"Tr_CandidateColumnDepartureTerm",
        },
    };
    inline constexpr form::FieldSpec statusChangeDate{
        .regionId = enums::RegionId::FieldStatusChangeDate,
        .caption = L"Tr_Field_status_changeDate",
        .value = refl::Path{ &model::EventDraft::eventDate },
        .candidate = {
            .value = &CandidateRecord::statusChangeDate,
        },
    };
}