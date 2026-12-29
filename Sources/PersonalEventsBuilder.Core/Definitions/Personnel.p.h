#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Query.h>

#include "../Configuration/Configuration.p.h"
#include "../Search/SearchFieldsCompositor.p.h"
#include "../Traits/PathTraitsSpecializations.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Data/EventData.h"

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
            static constexpr dt::TransferEntityDesc<data::Personal> candidate{};
            static constexpr dt::TransferEntityDesc<data::Personal> objAuthor{};
            static constexpr dt::TransferEntityDesc<data::Personal> reportingCandidate{};
            static constexpr dt::TransferEntityDesc<data::EventData> draft{};
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>> tbPersonnel{};

            static constexpr auto person = draft / &data::EventData::person;
            static constexpr auto report = draft / &data::EventData::report;
            static constexpr auto reportAuthor = report / &data::Report::author;
        };

        struct Transfers {
            static constexpr auto applyCandidate = dt::TransferDesc{
                Entities::candidate >> Entities::person,
            };

            static constexpr auto applyReportingCandidate = dt::TransferDesc{
                Entities::reportingCandidate >> Entities::reportAuthor,
            };

            static constexpr auto ReadCandidate(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::fullName
                        >> Entities::candidate / &data::Personal::fullName / &data::DeclinableText::nominative,
                    row / Source::Columns::rank
                        >> Entities::candidate / &data::Personal::rank / &data::DeclinableText::nominative,
                    row / Source::Columns::taxId
                        >> Entities::candidate / &data::Personal::taxId,
                    row / Source::Columns::positionCode
                        >> Entities::candidate / &data::Personal::positionCode,
                    row / Source::Columns::position
                        >> Entities::candidate / &data::Personal::positionTitle / &data::DeclinableText::nominative,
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
                .value = Entities::person / &data::Personal::rank / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldRank,
            };
            static constexpr form::FormFieldLayoutDesc name{
                .caption = L"Tr_Field_person_fullName",
                .value = Entities::person / &data::Personal::fullName / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldName,
            };
            static constexpr form::FormFieldLayoutDesc taxId{
                .caption = L"Tr_Field_person_taxId",
                .value = Entities::person / &data::Personal::taxId,
                .regionId = enums::RegionId::FieldTaxId,
            };
            static constexpr form::FormFieldLayoutDesc positionCode{
                .caption = L"Tr_Field_position_code",
                .value = Entities::person / &data::Personal::positionCode,
                .regionId = enums::RegionId::FieldPositionCode,
            };
            static constexpr form::FormFieldLayoutDesc positionTitle{
                .caption = L"Tr_Field_position_title",
                .value = Entities::person / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldPositionTitle,
            };
            static constexpr form::FormFieldLayoutDesc reportRank{
                .caption = L"Tr_Field_report_rank",
                .value = Entities::reportAuthor / &data::Personal::rank / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldReportRank,
            };
            static constexpr form::FormFieldLayoutDesc reportName{
                .caption = L"Tr_Field_report_fullName",
                .value = Entities::reportAuthor / &data::Personal::fullName / &data::DeclinableText::nominative,
                .regionId = enums::RegionId::FieldReportName,
            };
            static constexpr form::FormFieldLayoutDesc reportPositionCode{
                .caption = L"Tr_Field_report_positionCode",
                .value = Entities::reportAuthor / &data::Personal::positionCode,
                .regionId = enums::RegionId::FieldReportPositionCode,
            };
            static constexpr form::FormFieldLayoutDesc incomingNumber{
                .caption = L"Tr_Field_incoming_number",
                .value = Entities::report / &data::Report::incomingNumber,
                .regionId = enums::RegionId::FieldIncomingNumber,
            };
            static constexpr form::FormFieldLayoutDesc incomingDate{
                .caption = L"Tr_Field_incoming_date",
                .value = Entities::report / &data::Report::incomingDate,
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
            static constexpr presentation::table::TableColumnLayoutDesc reportRank{
                .name = L"reportRank",
                .value = Entities::reportingCandidate / &data::Personal::rank / &data::DeclinableText::nominative,
                .caption = Fields::reportRank.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc reportName{
                .name = L"reportName",
                .value = Entities::reportingCandidate / &data::Personal::fullName / &data::DeclinableText::nominative,
                .caption = Fields::reportName.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc reportPositionCode{
                .name = L"reportPositionCode",
                .value = Entities::reportingCandidate / &data::Personal::positionCode,
                .caption = Fields::reportPositionCode.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc rank{
                .name = L"rank",
                .value = Entities::candidate / &data::Personal::rank / &data::DeclinableText::nominative,
                .caption = Fields::rank.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc fullName{
                .name = L"fullName",
                .value = Entities::candidate / &data::Personal::fullName / &data::DeclinableText::nominative,
                .caption = Fields::name.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc taxId{
                .name = L"taxId",
                .value = Entities::candidate / &data::Personal::taxId,
                .caption = Fields::taxId.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc positionCode{
                .name = L"positionCode",
                .value = Entities::candidate / &data::Personal::positionCode,
                .caption = Fields::positionCode.caption,
            };
            static constexpr presentation::table::TableColumnLayoutDesc position{
                .name = L"position",
                .value = Entities::candidate / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                .caption = Fields::positionTitle.caption,
            };
        };
    };
}