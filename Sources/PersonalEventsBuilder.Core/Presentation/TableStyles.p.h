#pragma once
#include <UnitOffice/Excel.Core/Column.h>
#include <UnitOffice/Excel.Core/Row.h>

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Style/StyleResolver.h"
#include "Workspace/CandidateColumns.p.h"

#include <string_view>

namespace unitoffice::personaleventsbuilder::core::presentation {
    struct TableHeader {};

    template<>
    struct style::StyleTraits<excel::core::Column> {
        using Columns_t = definitions::Personnel::Source::Columns;

        static constexpr style::Style defaults{ .width = 2 };
        static constexpr style::StyleRule<excel::core::Column> rules[] = {
            { Columns_t::fullName, { .width = 4 } },
            { Columns_t::position, { .width = 4 } },
        };

        static constexpr std::wstring_view Key(const excel::core::Column& column) {
            const auto name = column.ResultName();
            for (const auto& candidate : workspace::candidateColumns) {
                if (name == candidate.caption) {
                    return candidate.source.ResultName();
                }
            }
            return name;
        }
    };

    template<>
    struct style::StyleTraits<excel::core::Row> {
        static constexpr style::Style defaults{ .height = 6 };
    };

    template<>
    struct style::StyleTraits<TableHeader> {
        static constexpr style::Style defaults{ .height = 5 };
    };
}