#pragma once
#include "Declension.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    struct Ranks {
        struct Columns : Declension::Columns {
            static constexpr excel::core::Column rank{ .alias = L"rank" };
        };

        static constexpr auto source = DeclensionSource{
            .query = Declension::Queries::PersonnelForms(Columns::rank),
            .sheetId = L"ranks",
            .workbookId = L"main",
            .key = Columns::rank,
        };

        static constexpr auto transfer = Declension::Transfers::personnel >> Declension::Transfers::Nominative(Columns::rank);
    };
}