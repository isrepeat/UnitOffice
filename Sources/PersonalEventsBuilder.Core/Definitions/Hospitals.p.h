#pragma once
#include "Declension.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    struct Hospitals {
        struct Columns : Declension::Columns {
            static constexpr excel::core::Column group{ .alias = L"group" };
            static constexpr excel::core::Column name{ .alias = L"name" };
        };

        static constexpr auto source = DeclensionSource{
            .query = excel::core::Query{
                LR"(
                    SELECT
                        {0:name} AS {0:alias},
                        {1:name} AS {1:alias},
                        {2:name} AS {2:alias}
                    FROM {3:name}
                    WHERE {4:name} = 'Hospital'
                )",
                Columns::name,
                Columns::genitive,
                Columns::accusative,
                excel::core::Sheet{},
                Columns::group,
            },
            .sheetId = L"hospitals",
            .workbookId = L"institutions",
            .key = Columns::name,
        };

        static constexpr auto transfer = Declension::Transfers::common >> Declension::Transfers::Nominative(Columns::name);
    };
}