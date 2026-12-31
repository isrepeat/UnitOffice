#pragma once
#include "SearchFieldsCompositor.p.h"

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core::search {
    template<const auto& FIELDS, class TApply, const auto& COLUMNS>
    struct CandidateRoute {
        using Apply_t = TApply;
        static constexpr auto& fields = FIELDS;
        static constexpr auto& columns = COLUMNS;
    };

    template<class TRead, class... TRoutes>
    struct CandidatePipeline {
        using Read_t = TRead;
        static constexpr auto fields = SearchFieldsCompositor::st_Combine(TRoutes::fields...);

        static constexpr auto& candidate = Read_t::target.Root();

        static_assert(((&candidate == &TRoutes::Apply_t::source.Root()) && ...), "Candidate ports must use the same entity");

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