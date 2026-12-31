#pragma once
#include "../Framework/Pipeline/Connect.p.h"
#include "../Search/CandidatePipeline.p.h"

#include "Connections/ApplyPersonal.p.h"
#include "Connections/ReadPersonal.p.h"
#include "Nodes/Candidates.p.h"
#include "Nodes/Personnel.p.h"
#include "Nodes/Draft.p.h"
#include "Nodes/Form.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    struct Composition {
        using Personnel_t = nodes::Personnel;
        using Draft_t = nodes::Draft;
        using Form_t = nodes::Form<Draft_t::Outputs>;
        using Candidates_t = nodes::Candidates<Form_t::Fields>;

        struct Connections {
            using ReadCandidate_t = framework::pipeline::Connect<
                Personnel_t::Outputs::outPersonal,
                connections::ReadPersonal,
                Candidates_t::Inputs::inCandidate
            >;

            using ApplyCandidate_t = framework::pipeline::Connect<
                Candidates_t::Outputs::outCandidate,
                connections::ApplyPersonal,
                Draft_t::Inputs::inPerson
            >;

            using ApplyReportAuthor_t = framework::pipeline::Connect<
                Candidates_t::Outputs::outCandidate,
                connections::ApplyPersonal,
                Draft_t::Inputs::inReportAuthor
            >;
        };

        struct SearchFields {
            using Fields_t = Form_t::Fields;
            static constexpr auto& columns = Personnel_t::Outputs::outPersonal.columns;

            static constexpr auto person = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields_t::name.regionId, columns.fullName },
                search::SearchField{ Fields_t::taxId.regionId, columns.taxId }
            );

            static constexpr auto reportAuthor = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields_t::reportName.regionId, columns.fullName }
            );
        };

        using Pipeline_t = search::CandidatePipeline<
            Connections::ReadCandidate_t,
            search::CandidateRoute<SearchFields::person, Connections::ApplyCandidate_t, Candidates_t::personColumns>,
            search::CandidateRoute<SearchFields::reportAuthor, Connections::ApplyReportAuthor_t, Candidates_t::reportColumns>
        >;
    };
}