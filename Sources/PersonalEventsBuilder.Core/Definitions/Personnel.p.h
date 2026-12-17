#pragma once
#include "../Presentation/Workspace/FormDescription.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::personnel {
    namespace form = presentation::workspace::form;

    namespace fields {
        inline constexpr form::FieldSpec rank{
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
        };
        inline constexpr form::FieldSpec name{
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
        };
        inline constexpr form::FieldSpec taxId{
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
        };
        inline constexpr form::FieldSpec positionCode{
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
        };
        inline constexpr form::FieldSpec positionTitle{
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
        };
        inline constexpr form::FieldSpec reportRank{
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
        };
        inline constexpr form::FieldSpec reportName{
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
        };
        inline constexpr form::FieldSpec reportPositionCode{
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
        };
        inline constexpr form::FieldSpec incomingNumber{
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
        };
        inline constexpr form::FieldSpec incomingDate{
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
        };
    }
}