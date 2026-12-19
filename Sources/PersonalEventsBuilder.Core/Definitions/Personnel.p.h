#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Query.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Personal.h"
#include "PathTraitsSpecializations.p.h"

#include <cstddef>
#include <string>

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
    namespace form = presentation::form;

    struct Personnel {
        struct Layouts {
            static constexpr form::FormFieldLayoutDesc rank{
                .regionId = enums::RegionId::FieldRank,
                .caption = L"Tr_Field_person_rank",
            };
            static constexpr form::FormFieldLayoutDesc name{
                .regionId = enums::RegionId::FieldName,
                .caption = L"Tr_Field_person_fullName",
            };
            static constexpr form::FormFieldLayoutDesc taxId{
                .regionId = enums::RegionId::FieldTaxId,
                .caption = L"Tr_Field_person_taxId",
            };
            static constexpr form::FormFieldLayoutDesc positionCode{
                .regionId = enums::RegionId::FieldPositionCode,
                .caption = L"Tr_Field_position_code",
            };
            static constexpr form::FormFieldLayoutDesc positionTitle{
                .regionId = enums::RegionId::FieldPositionTitle,
                .caption = L"Tr_Field_position_title",
            };
            static constexpr form::FormFieldLayoutDesc reportRank{
                .regionId = enums::RegionId::FieldReportRank,
                .caption = L"Tr_Field_report_rank",
            };
            static constexpr form::FormFieldLayoutDesc reportName{
                .regionId = enums::RegionId::FieldReportName,
                .caption = L"Tr_Field_report_fullName",
            };
            static constexpr form::FormFieldLayoutDesc reportPositionCode{
                .regionId = enums::RegionId::FieldReportPositionCode,
                .caption = L"Tr_Field_report_positionCode",
            };
            static constexpr form::FormFieldLayoutDesc incomingNumber{
                .regionId = enums::RegionId::FieldIncomingNumber,
                .caption = L"Tr_Field_incoming_number",
            };
            static constexpr form::FormFieldLayoutDesc incomingDate{
                .regionId = enums::RegionId::FieldIncomingDate,
                .caption = L"Tr_Field_incoming_date",
            };
        };

        struct Rows : excel::core::Rows {
            static constexpr excel::core::Row first{ 0 };
        };

        struct Columns : excel::core::Columns {
            static constexpr excel::core::Column fullName{ L"ПІБ" };
            static constexpr excel::core::Column rank{ L"Звання" };
            static constexpr excel::core::Column taxId{ L"РНОКПП" };
            static constexpr excel::core::Column position{ L"Посада" };
        };

        struct Queries {
            static constexpr auto load = excel::core::Query{
                L"SELECT {0}, {1}, {2}, {3} FROM [Personnel$]",
                Columns::fullName,
                Columns::rank,
                Columns::taxId,
                Columns::position,
            };

            static constexpr auto findByTaxId = excel::core::Query{
                L"SELECT {0}, {1}, {2}, {3} FROM [Personnel$] WHERE {2} = ?",
                Columns::fullName,
                Columns::rank,
                Columns::taxId,
                Columns::position,
            };
        };

        struct Entities {
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>> tbPersonnel{};
            static constexpr dt::TransferEntityDesc<data::Personal> objAuthor{};
        };

        struct Transfers {
            static constexpr auto LoadAuthor(std::size_t index) {
                const auto row = Entities::tbPersonnel / Rows::At(index);
                return dt::TransferDesc{
                    row / Columns::fullName >> Entities::objAuthor / &data::Personal::fullName,
                    row / Columns::rank >> Entities::objAuthor / &data::Personal::rank,
                    row / Columns::taxId >> Entities::objAuthor / &data::Personal::taxId,
                };
            }
        };
    };
}