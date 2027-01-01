#pragma once
#include "SearchFieldsCompositor.p.h"

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core::search {
    template<const auto& FIELDS, const auto& APPLY, const auto& COLUMNS>
    struct CandidateRoute {
        static constexpr auto& apply = APPLY;
        static constexpr auto& fields = FIELDS;
        static constexpr auto& columns = COLUMNS;
    };

    template<const auto& READ, class... TRoutes>
    struct CandidatePipeline {
        static constexpr auto& read = READ;
        static constexpr auto fields = SearchFieldsCompositor::st_Combine(TRoutes::fields...);

        static constexpr auto& candidate = read.Target().Root();

        static_assert(((&candidate == &TRoutes::apply.Source().Root()) && ...), "Candidate ports must use the same entity");

        static void Visit(enums::RegionId searchField, auto visitorFn) {
            const auto visitRoute = [&](auto route) {
                if (!route.fields.Contains(searchField)) {
                    return false;
                }
                visitorFn(route);
                return true;
            };
            if (!(visitRoute(TRoutes{}) || ...)) {
                throw std::invalid_argument("Unknown candidate search field");
            }
        }
    };
}