#pragma once
#include <type_traits>
#include <cstddef>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::search {
    template<class TPipeline>
    struct CandidateRows {
        using Source_t = std::remove_cvref_t<decltype(TPipeline::read.Source())>;
        using Row_t = typename std::remove_cvref_t<decltype(TPipeline::read.Target())>::Root_t;

        static std::vector<Row_t> Read(const typename Source_t::Contract_t::Table_t& source) {
            std::vector<Row_t> rows(source.RowCount());
            for (std::size_t index = 0; index < rows.size(); ++index) {
                TPipeline::read.Execute(source.RowAt(index), rows[index]);
            }
            return rows;
        }
    };
}