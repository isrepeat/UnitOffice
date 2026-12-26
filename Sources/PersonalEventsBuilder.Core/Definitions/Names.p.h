#pragma once
#include "Declension.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    struct Names {
        struct Columns : Declension::Columns {
            static constexpr excel::core::Column taxId{ .alias = L"taxId" };
        };

        static constexpr auto source = DeclensionSource{
            .query = Declension::Queries::PersonnelForms(Columns::taxId),
            .sheetId = L"names",
            .workbookId = L"main",
            .key = Columns::taxId,
        };

        static constexpr auto transfer = Declension::Transfers::personnel;
    };
}