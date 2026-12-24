#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    struct CandidatesTableComposition {
        static constexpr auto columns = grid::GridCompositor::st_Row(
            grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::rank,
                FormComposition::primary[definitions::Personnel::Fields::rank].Horizontal()
            ),
            grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::fullName,
                FormComposition::primary[definitions::Personnel::Fields::name].Horizontal()
            ),
            grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::taxId,
                FormComposition::primary[definitions::Personnel::Fields::taxId].Horizontal()
            ),
            grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::position,
                grid::GridCompositor::st_Span(
                    FormComposition::primary[definitions::Personnel::Fields::positionCode].Horizontal(),
                    FormComposition::primary[definitions::Personnel::Fields::positionTitle].Horizontal()
                )
            )
        );

        static constexpr table::TableLayoutDesc candidates{
            .regionId = enums::RegionId::CandidatesTable,
            .columns = columns.regions,
        };

        static constexpr auto composition = grid::GridCompositor::st_Compose(
            grid::GridCompositor::st_Primary(enums::GroupId::Candidates, candidates)
        );
    };
}