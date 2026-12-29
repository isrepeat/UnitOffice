#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Query.h>

#include "../Configuration/Configuration.p.h"
#include "../Search/SearchFieldsCompositor.p.h"
#include "../Traits/PathTraitsSpecializations.p.h"
#include "../Data/Personal.p.h"
#include "../Data/Report.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/Values.h"

#include <cstddef>
#include <string>

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;
    namespace form = presentation::form;

    struct Personnel {
        struct Source {
            static constexpr std::wstring_view workbookId = L"main";
            static constexpr std::wstring_view sheetId = L"personnel";
            static constexpr excel::core::Sheet sheet{ L"Personnel$" };

            struct Columns : excel::core::Columns {
                static constexpr excel::core::Column fullName{ .name = L"ПІБ", .alias = L"fullName" };
                static constexpr excel::core::Column rank{ .name = L"Звання", .alias = L"rank" };
                static constexpr excel::core::Column taxId{ .name = L"РНОКПП", .alias = L"taxId" };
                static constexpr excel::core::Column positionCode{ .name = L"Код посади", .alias = L"positionCode" };
                static constexpr excel::core::Column position{ .name = L"Посада", .alias = L"position" };
            };

            struct Rows : excel::core::Rows {
                static constexpr excel::core::Row first{ 0 };
            };

            struct Queries {
                static constexpr auto load = excel::core::Query{
                    LR"(
                        SELECT
                            {0:name} AS {0:alias},
                            {1:name} AS {1:alias},
                            {2:name} AS {2:alias},
                            {3:name} AS {3:alias},
                            {4:name} AS {4:alias}
                        FROM {5:name}
                        ORDER BY {0:name}, {2:name}
                    )",
                    Columns::fullName,
                    Columns::rank,
                    Columns::taxId,
                    Columns::position,
                    Columns::positionCode,
                    sheet,
                };

                static constexpr auto findByTaxId = excel::core::Query{
                    LR"(
                        SELECT
                            {0:name} AS {0:alias},
                            {1:name} AS {1:alias},
                            {2:name} AS {2:alias},
                            {3:name} AS {3:alias}
                        FROM {4:name}
                        WHERE {2:name} = ?
                    )",
                    Columns::fullName,
                    Columns::rank,
                    Columns::taxId,
                    Columns::position,
                    sheet,
                };
            };

            template<class... TArguments>
            static excel::core::TableSource Resolve(const configuration::Configuration& config, const excel::core::Query<TArguments...>& query) {
                return config.GetWorkbook(workbookId).MakeSource(sheetId, query);
            }
        };

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Report> report{};
            static constexpr dt::TransferEntityDesc<data::Personal> person{};
            static constexpr dt::TransferEntityDesc<data::Values_t> values{};
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>> tbPersonnel{};
            static constexpr dt::TransferEntityDesc<data::Personal> objAuthor{};
        };

        struct Transfers {
            static constexpr auto ReadPerson() {
                return dt::TransferDesc{
                    Entities::values / enums::ValueId::PersonTaxId
                        >> Entities::person / &data::Personal::taxId,
                    Entities::values / enums::ValueId::PersonPositionCode
                        >> Entities::person / &data::Personal::positionCode,
                    Entities::values / enums::ValueId::PersonRank
                        >> Entities::person / &data::Personal::rank / &data::DeclinableText::nominative,
                    Entities::values / enums::ValueId::PersonName
                        >> Entities::person / &data::Personal::fullName / &data::DeclinableText::nominative,
                    Entities::values / enums::ValueId::PersonPositionTitle
                        >> Entities::person / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                };
            }

            static constexpr auto ReadReport() {
                return dt::TransferDesc{
                    Entities::values / enums::ValueId::ReportAuthorTaxId
                        >> Entities::report / &data::Report::author / &data::Personal::taxId,
                    Entities::values / enums::ValueId::ReportAuthorPositionTitle
                        >> Entities::report / &data::Report::author / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                    Entities::values / enums::ValueId::ReportAuthorPositionCode
                        >> Entities::report / &data::Report::author / &data::Personal::positionCode,
                    Entities::values / enums::ValueId::ReportAuthorRank
                        >> Entities::report / &data::Report::author / &data::Personal::rank / &data::DeclinableText::nominative,
                    Entities::values / enums::ValueId::ReportAuthorName
                        >> Entities::report / &data::Report::author / &data::Personal::fullName / &data::DeclinableText::nominative,
                    Entities::values / enums::ValueId::ReportIncomingDate
                        >> Entities::report / &data::Report::incomingDate,
                    Entities::values / enums::ValueId::ReportIncomingNumber
                        >> Entities::report / &data::Report::incomingNumber,
                };
            }

            static constexpr auto ApplyCandidate(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::fullName
                        >> Entities::values / enums::ValueId::PersonName,
                    row / Source::Columns::rank
                        >> Entities::values / enums::ValueId::PersonRank,
                    row / Source::Columns::taxId
                        >> Entities::values / enums::ValueId::PersonTaxId,
                    row / Source::Columns::positionCode
                        >> Entities::values / enums::ValueId::PersonPositionCode,
                    row / Source::Columns::position
                        >> Entities::values / enums::ValueId::PersonPositionTitle,
                };
            }

            static constexpr auto ApplyReportingCandidate(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::taxId
                        >> Entities::values / enums::ValueId::ReportAuthorTaxId,
                    row / Source::Columns::position
                        >> Entities::values / enums::ValueId::ReportAuthorPositionTitle,
                    row / Source::Columns::fullName
                        >> Entities::values / enums::ValueId::ReportAuthorName,
                    row / Source::Columns::rank
                        >> Entities::values / enums::ValueId::ReportAuthorRank,
                    row / Source::Columns::positionCode
                        >> Entities::values / enums::ValueId::ReportAuthorPositionCode,
                };
            }

            static constexpr auto LoadAuthor(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::fullName >> Entities::objAuthor / &data::Personal::fullName / &data::DeclinableText::nominative,
                    row / Source::Columns::rank >> Entities::objAuthor / &data::Personal::rank / &data::DeclinableText::nominative,
                    row / Source::Columns::taxId >> Entities::objAuthor / &data::Personal::taxId,
                };
            }
        };

        struct Fields {
            static constexpr form::FormFieldLayoutDesc rank{
                .caption = L"Tr_Field_person_rank",
                .valueId = enums::ValueId::PersonRank,
                .regionId = enums::RegionId::FieldRank,
            };
            static constexpr form::FormFieldLayoutDesc name{
                .caption = L"Tr_Field_person_fullName",
                .valueId = enums::ValueId::PersonName,
                .regionId = enums::RegionId::FieldName,
            };
            static constexpr form::FormFieldLayoutDesc taxId{
                .caption = L"Tr_Field_person_taxId",
                .valueId = enums::ValueId::PersonTaxId,
                .regionId = enums::RegionId::FieldTaxId,
            };
            static constexpr form::FormFieldLayoutDesc positionCode{
                .caption = L"Tr_Field_position_code",
                .valueId = enums::ValueId::PersonPositionCode,
                .regionId = enums::RegionId::FieldPositionCode,
            };
            static constexpr form::FormFieldLayoutDesc positionTitle{
                .caption = L"Tr_Field_position_title",
                .valueId = enums::ValueId::PersonPositionTitle,
                .regionId = enums::RegionId::FieldPositionTitle,
            };
            static constexpr form::FormFieldLayoutDesc reportRank{
                .caption = L"Tr_Field_report_rank",
                .valueId = enums::ValueId::ReportAuthorRank,
                .regionId = enums::RegionId::FieldReportRank,
            };
            static constexpr form::FormFieldLayoutDesc reportName{
                .caption = L"Tr_Field_report_fullName",
                .valueId = enums::ValueId::ReportAuthorName,
                .regionId = enums::RegionId::FieldReportName,
            };
            static constexpr form::FormFieldLayoutDesc reportPositionCode{
                .caption = L"Tr_Field_report_positionCode",
                .valueId = enums::ValueId::ReportAuthorPositionCode,
                .regionId = enums::RegionId::FieldReportPositionCode,
            };
            static constexpr form::FormFieldLayoutDesc incomingNumber{
                .caption = L"Tr_Field_incoming_number",
                .valueId = enums::ValueId::ReportIncomingNumber,
                .regionId = enums::RegionId::FieldIncomingNumber,
            };
            static constexpr form::FormFieldLayoutDesc incomingDate{
                .caption = L"Tr_Field_incoming_date",
                .valueId = enums::ValueId::ReportIncomingDate,
                .regionId = enums::RegionId::FieldIncomingDate,
            };
        };

        struct SearchFields {
            static constexpr auto person = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields::name.regionId, Source::Columns::fullName },
                search::SearchField{ Fields::taxId.regionId, Source::Columns::taxId }
            );

            static constexpr auto reportAuthor = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields::reportName.regionId, Source::Columns::fullName }
            );

            static constexpr auto all = search::SearchFieldsCompositor::st_Combine(
                person,
                reportAuthor
            );
        };

        struct Columns {
            using Column_t = presentation::table::KeyedColumn<enums::ValueId, enums::ValueName>;

            static constexpr Column_t reportRank{
                .key = Fields::reportRank.valueId,
                .caption = Fields::reportRank.caption,
            };
            static constexpr Column_t reportName{
                .key = Fields::reportName.valueId,
                .caption = Fields::reportName.caption,
            };
            static constexpr Column_t reportPositionCode{
                .key = Fields::reportPositionCode.valueId,
                .caption = Fields::reportPositionCode.caption,
            };
            static constexpr Column_t rank{
                .key = Fields::rank.valueId,
                .caption = Fields::rank.caption,
            };
            static constexpr Column_t fullName{
                .key = Fields::name.valueId,
                .caption = Fields::name.caption,
            };
            static constexpr Column_t taxId{
                .key = Fields::taxId.valueId,
                .caption = Fields::taxId.caption,
            };
            static constexpr Column_t positionCode{
                .key = Fields::positionCode.valueId,
                .caption = Fields::positionCode.caption,
            };
            static constexpr Column_t position{
                .key = Fields::positionTitle.valueId,
                .caption = Fields::positionTitle.caption,
            };
        };
    };
}