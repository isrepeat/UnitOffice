#pragma once
#include "Declension.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    struct Positions {
        struct Columns : Declension::Columns {
            static constexpr excel::core::Column code{ .alias = L"code" };
        };

        static constexpr auto source = DeclensionSource{
            .query = Declension::Queries::PersonnelForms(Columns::code),
            .sheetId = L"positions",
            .workbookId = L"main",
            .key = Columns::code,
        };

        static constexpr auto transfer = Declension::Transfers::personnel;
    };
}