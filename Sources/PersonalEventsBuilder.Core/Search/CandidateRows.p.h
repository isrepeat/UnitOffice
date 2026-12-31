#pragma once
#include <cstddef>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::search {
    template<class TPipeline>
    struct CandidateRows {
        using Read_t = typename TPipeline::Read_t;
        using Row_t = typename Read_t::Output_t;

        static std::vector<Row_t> Read(const typename Read_t::Input_t& source) {
            std::vector<Row_t> rows(source.RowCount());
            for (std::size_t index = 0; index < rows.size(); ++index) {
                Read_t::Execute(source, rows[index], index);
            }
            return rows;
        }
    };
}