#pragma once
#include <UnitOffice/Excel.Core/Column.h>

#include "../../Definitions/Personnel.p.h"

namespace unitoffice::personaleventsbuilder::core::presentation::workspace {
    // В тестовой таблице заголовками служат ключи локализации.
    struct CandidateColumn {
        excel::core::Column source;
        const wchar_t* caption;
    };

    inline constexpr CandidateColumn candidateColumns[] = {
        { definitions::Personnel::Source::Columns::rank, L"Tr_Field_person_rank" },
        { definitions::Personnel::Source::Columns::fullName, L"Tr_Field_person_fullName" },
        { definitions::Personnel::Source::Columns::taxId, L"Tr_Field_person_taxId" },
        { definitions::Personnel::Source::Columns::position, L"Tr_Field_position_title" },
    };
}