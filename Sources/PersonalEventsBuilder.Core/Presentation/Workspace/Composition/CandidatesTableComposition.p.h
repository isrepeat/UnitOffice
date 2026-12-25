#pragma once
#include "../../Table/TableLayoutDesc.p.h"

#include "FormComposition.p.h"
#include "Composition.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace::composition {
    struct CandidatesTableComposition {
        static constexpr auto columns = framework::grid::GridCompositor::st_Row(
            framework::grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::rank,
                FormComposition::primary[definitions::Personnel::Fields::rank].Horizontal()
            ),
            framework::grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::fullName,
                FormComposition::primary[definitions::Personnel::Fields::name].Horizontal()
            ),
            framework::grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::taxId,
                FormComposition::primary[definitions::Personnel::Fields::taxId].Horizontal()
            ),
            framework::grid::GridCompositor::st_Align(
                definitions::Personnel::Columns::position,
                framework::grid::GridCompositor::st_Span(
                    FormComposition::primary[definitions::Personnel::Fields::positionCode].Horizontal(),
                    FormComposition::primary[definitions::Personnel::Fields::positionTitle].Horizontal()
                )
            )
        );

        static constexpr table::TableLayoutDesc candidates{
            .regionId = enums::RegionId::CandidatesTable,
            .columns = columns.regions,
            .style = Composition::tableStyle,
        };

        static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
            framework::grid::GridCompositor::st_Primary(enums::GroupId::Candidates, candidates)
        );
    };
}