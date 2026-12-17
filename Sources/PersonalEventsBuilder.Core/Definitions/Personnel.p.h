#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FieldDesc.h"

namespace unitoffice::personaleventsbuilder::core::definitions::personnel {
    namespace form = presentation::form;

    namespace fields {
        inline constexpr form::FieldDesc rank{
            .regionId = enums::RegionId::FieldRank,
            .caption = L"Tr_Field_person_rank",
        };
        inline constexpr form::FieldDesc name{
            .regionId = enums::RegionId::FieldName,
            .caption = L"Tr_Field_person_fullName",
        };
        inline constexpr form::FieldDesc taxId{
            .regionId = enums::RegionId::FieldTaxId,
            .caption = L"Tr_Field_person_taxId",
        };
        inline constexpr form::FieldDesc positionCode{
            .regionId = enums::RegionId::FieldPositionCode,
            .caption = L"Tr_Field_position_code",
        };
        inline constexpr form::FieldDesc positionTitle{
            .regionId = enums::RegionId::FieldPositionTitle,
            .caption = L"Tr_Field_position_title",
        };
        inline constexpr form::FieldDesc reportRank{
            .regionId = enums::RegionId::FieldReportRank,
            .caption = L"Tr_Field_report_rank",
        };
        inline constexpr form::FieldDesc reportName{
            .regionId = enums::RegionId::FieldReportName,
            .caption = L"Tr_Field_report_fullName",
        };
        inline constexpr form::FieldDesc reportPositionCode{
            .regionId = enums::RegionId::FieldReportPositionCode,
            .caption = L"Tr_Field_report_positionCode",
        };
        inline constexpr form::FieldDesc incomingNumber{
            .regionId = enums::RegionId::FieldIncomingNumber,
            .caption = L"Tr_Field_incoming_number",
        };
        inline constexpr form::FieldDesc incomingDate{
            .regionId = enums::RegionId::FieldIncomingDate,
            .caption = L"Tr_Field_incoming_date",
        };
    }
}