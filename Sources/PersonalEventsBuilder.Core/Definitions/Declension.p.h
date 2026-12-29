#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Query.h>

#include "../Configuration/Configuration.p.h"
#include "../Traits/PathTraitsSpecializations.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Data/DeclinableText.h"

#include <string_view>
#include <string>

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace dt = datatransfer::core;

    template<class TQuery>
    struct DeclensionSource {
        TQuery query;
        std::wstring_view sheetId;
        std::wstring_view workbookId;
        excel::core::Column key;

        excel::core::TableSource Resolve(const configuration::Configuration& configuration) const {
            return configuration.GetWorkbook(this->workbookId).MakeSource(this->sheetId, this->query);
        }
    };

    struct Declension {
        struct Columns : excel::core::Columns {
            static constexpr excel::core::Column dative{ .alias = L"dative" };
            static constexpr excel::core::Column genitive{ .alias = L"genitive" };
            static constexpr excel::core::Column accusative{ .alias = L"accusative" };
        };

        struct Queries {
            static constexpr auto PersonnelForms(excel::core::Column key) {
                return excel::core::Query{
                    LR"(
                        SELECT
                            {0:name} AS {0:alias},
                            {1:name} AS {1:alias},
                            {2:name} AS {2:alias},
                            {3:name} AS {3:alias}
                        FROM {4:name}
                    )",
                    key,
                    Columns::genitive,
                    Columns::dative,
                    Columns::accusative,
                    excel::core::Sheet{},
                };
            }
        };

        struct Entities {
            static constexpr dt::TransferEntityDesc<excel::core::Table<std::wstring>::RowView_t> row{};
            static constexpr dt::TransferEntityDesc<data::DeclinableText> forms{};
        };

        struct Transfers {
            static constexpr auto common = dt::TransferDesc{
                Entities::row / Columns::genitive >> Entities::forms / &data::DeclinableText::genitive,
                Entities::row / Columns::accusative >> Entities::forms / &data::DeclinableText::accusative,
            };

            static constexpr auto personnel = dt::TransferDesc{
                common,
                Entities::row / Columns::dative >> Entities::forms / &data::DeclinableText::dative,
            };

            static constexpr auto Nominative(excel::core::Column column) {
                return dt::TransferDesc{
                    Entities::row / column >> Entities::forms / &data::DeclinableText::nominative,
                };
            }
        };
    };
}