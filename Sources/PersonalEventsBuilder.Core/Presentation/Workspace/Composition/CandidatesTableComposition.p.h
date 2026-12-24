#pragma once
#include "FormComposition.p.h"
#include "LayoutSchemas.p.h"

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

        static constexpr TableLayoutSchema schema{
            .regionKey = { enums::GroupId::Candidates, enums::RegionId::CandidatesTable },
            .columns = columns.regions,
        };
    };
}