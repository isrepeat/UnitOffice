#pragma once
#include "../Search/SearchFieldsCompositor.p.h"

#include "Nodes/Candidates.p.h"
#include "Nodes/Personnel.p.h"
#include "Nodes/Draft.p.h"
#include "Nodes/Form.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Module.h"

namespace unitoffice::personaleventsbuilder::core::definitions {
    namespace pipeline = udk::pipeline;

    struct Composition {
        using Personnel_t = nodes::Personnel;
        using Draft_t = nodes::Draft;
        using Form_t = nodes::Form<Draft_t::Outputs>;
        using Candidates_t = nodes::Candidates<Form_t::Fields>;

        static constexpr pipeline::Module<Personnel_t> nodePersonnel{};
        static constexpr pipeline::Module<Candidates_t> nodeCandidates{};
        static constexpr pipeline::Module<Draft_t> nodeDraft{};

        struct SearchFields {
            using Fields_t = Form_t::Fields;
            using Columns_t = Personnel_t::Source::Columns;

            static constexpr auto person = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields_t::name.regionId, Columns_t::fullName },
                search::SearchField{ Fields_t::taxId.regionId, Columns_t::taxId }
            );

            static constexpr auto reportAuthor = search::SearchFieldsCompositor::st_Fields(
                search::SearchField{ Fields_t::reportName.regionId, Columns_t::fullName }
            );
        };

        static constexpr auto fields = search::SearchFieldsCompositor::st_Combine(SearchFields::person, SearchFields::reportAuthor);

        static_assert(&nodeCandidates.inCandidate.Root() == &nodeCandidates.outCandidate.Root());
    };
}