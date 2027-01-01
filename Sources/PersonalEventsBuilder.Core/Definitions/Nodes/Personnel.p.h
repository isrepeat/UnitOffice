#pragma once
#include <UnitOffice/Excel.Core/Query.h>

#include "../../Configuration/Configuration.p.h"
#include "../Operators/ReadPersonal.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Ports.h"

namespace unitoffice::personaleventsbuilder::core::definitions::nodes {
    namespace dt = datatransfer::core;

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
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>> table{};
            static constexpr dt::TransferEntityDesc<contracts::IPersonalSource::Value_t> row{};
        };

        struct Operations {
            static constexpr operators::ReadPersonal<Source::Columns> opReadPersonal{};
            static constexpr operators::ReadPersonal<Source::Columns, false> opReadAuthor{};
        };

        struct Outputs {
            static constexpr auto outRow = udk::pipeline::Output<contracts::IPersonalSource>(Entities::row);
        };
    };
}