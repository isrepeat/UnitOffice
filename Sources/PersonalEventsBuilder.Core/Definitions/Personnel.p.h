#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Query.h>

#include "../Configuration/Configuration.p.h"
#include "../Search/SearchFieldsCompositor.p.h"
#include "../Traits/PathTraitsSpecializations.p.h"
#include "../Data/Personal.p.h"
#include "../Data/Report.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Workspace/FormValues.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableColumnLayoutDesc.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldLayoutDesc.h"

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

        using Values_t = presentation::workspace::FormValues::Values_t;

        struct Entities {
            static constexpr dt::TransferEntityDesc<data::Report> report{};
            static constexpr dt::TransferEntityDesc<data::Personal> person{};
            static constexpr dt::TransferEntityDesc<Values_t> formValues{};
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>> tbPersonnel{};
            static constexpr dt::TransferEntityDesc<data::Personal> objAuthor{};
        };

        struct Transfers {
            static constexpr auto ReadPerson() {
                return dt::TransferDesc{
                    Entities::formValues / Fields::taxId.regionId
                        >> Entities::person / &data::Personal::taxId,
                    Entities::formValues / Fields::positionCode.regionId
                        >> Entities::person / &data::Personal::positionCode,
                    Entities::formValues / Fields::rank.regionId
                        >> Entities::person / &data::Personal::rank / &data::DeclinableText::nominative,
                    Entities::formValues / Fields::name.regionId
                        >> Entities::person / &data::Personal::fullName / &data::DeclinableText::nominative,
                    Entities::formValues / Fields::positionTitle.regionId
                        >> Entities::person / &data::Personal::positionTitle / &data::DeclinableText::nominative,
                };
            }

            static constexpr auto ReadReport() {
                return dt::TransferDesc{
                    Entities::formValues / Fields::reportPositionCode.regionId
                        >> Entities::report / &data::Report::author / &data::Personal::positionCode,
                    Entities::formValues / Fields::reportRank.regionId
                        >> Entities::report / &data::Report::author / &data::Personal::rank / &data::DeclinableText::nominative,
                    Entities::formValues / Fields::reportName.regionId
                        >> Entities::report / &data::Report::author / &data::Personal::fullName / &data::DeclinableText::nominative,
                    Entities::formValues / Fields::incomingDate.regionId
                        >> Entities::report / &data::Report::incomingDate,
                    Entities::formValues / Fields::incomingNumber.regionId
                        >> Entities::report / &data::Report::incomingNumber,
                };
            }

            static constexpr auto ApplyCandidate(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::fullName >> Entities::formValues / Fields::name.regionId,
                    row / Source::Columns::rank >> Entities::formValues / Fields::rank.regionId,
                    row / Source::Columns::taxId >> Entities::formValues / Fields::taxId.regionId,
                    row / Source::Columns::positionCode >> Entities::formValues / Fields::positionCode.regionId,
                    row / Source::Columns::position >> Entities::formValues / Fields::positionTitle.regionId,
                };
            }

            static constexpr auto ApplyReportingCandidate(std::size_t index) {
                const auto row = Entities::tbPersonnel / Source::Rows::At(index);
                return dt::TransferDesc{
                    row / Source::Columns::fullName >> Entities::formValues / Fields::reportName.regionId,
                    row / Source::Columns::rank >> Entities::formValues / Fields::reportRank.regionId,
                    row / Source::Columns::positionCode >> Entities::formValues / Fields::reportPositionCode.regionId,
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
                .source = Source::Columns::rank,
                .caption = Fields::reportRank.caption,
                .searchFields = SearchFields::reportAuthor.RegionIds(),
                .resultName = L"reportRank",
            };
            static constexpr presentation::table::TableColumnLayoutDesc reportName{
                .source = Source::Columns::fullName,
                .caption = Fields::reportName.caption,
                .searchFields = SearchFields::reportAuthor.RegionIds(),
                .resultName = L"reportName",
            };
            static constexpr presentation::table::TableColumnLayoutDesc reportPositionCode{
                .source = Source::Columns::positionCode,
                .caption = Fields::reportPositionCode.caption,
                .searchFields = SearchFields::reportAuthor.RegionIds(),
                .resultName = L"reportPositionCode",
            };
            static constexpr presentation::table::TableColumnLayoutDesc rank{
                .source = Source::Columns::rank,
                .caption = Fields::rank.caption,
                .searchFields = SearchFields::person.RegionIds(),
            };
            static constexpr presentation::table::TableColumnLayoutDesc fullName{
                .source = Source::Columns::fullName,
                .caption = Fields::name.caption,
                .searchFields = SearchFields::person.RegionIds(),
            };
            static constexpr presentation::table::TableColumnLayoutDesc taxId{
                .source = Source::Columns::taxId,
                .caption = Fields::taxId.caption,
                .searchFields = SearchFields::person.RegionIds(),
            };
            static constexpr presentation::table::TableColumnLayoutDesc positionCode{
                .source = Source::Columns::positionCode,
                .caption = Fields::positionCode.caption,
                .searchFields = SearchFields::person.RegionIds(),
            };
            static constexpr presentation::table::TableColumnLayoutDesc position{
                .source = Source::Columns::position,
                .caption = Fields::positionTitle.caption,
                .searchFields = SearchFields::person.RegionIds(),
            };
        };
    };
}