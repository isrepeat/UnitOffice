#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct CandidatesTableComposition {
        using Grid_t = framework::grid::GridCompositor;

        static constexpr table::TableRowLayoutDesc header{};
        static constexpr table::TableRowLayoutDesc row{};

        static constexpr auto columns = Grid_t::st_Columns(
            definitions::Personnel::Columns::rank.AlignHorizontallyTo(
                FormComposition::primary.GetHorizontalRange(definitions::Personnel::Fields::rank)
            ),
            definitions::Personnel::Columns::fullName.AlignHorizontallyTo(
                FormComposition::primary.GetHorizontalRange(definitions::Personnel::Fields::name)
            ),
            definitions::Personnel::Columns::taxId.AlignHorizontallyTo(
                FormComposition::primary.GetHorizontalRange(definitions::Personnel::Fields::taxId)
            ),
            definitions::Personnel::Columns::position.AlignHorizontallyTo(
                FormComposition::primary.GetHorizontalSpan(
                    definitions::Personnel::Fields::positionCode,
                    definitions::Personnel::Fields::positionTitle
                )
            )
        );

        static constexpr auto rows = Grid_t::st_Rows(
            header.Height(5),
            Grid_t::st_Items(table::TableData::rows, row.Height(6))
        );

        static constexpr table::TableLayoutDesc candidates{
            enums::RegionId::CandidatesTable,
            Grid_t::st_Grid(columns, rows),
        };

        static constexpr auto composition = Grid_t::st_Compose(
            Grid_t::st_Primary(enums::GroupId::Candidates, candidates)
        );
    };
}