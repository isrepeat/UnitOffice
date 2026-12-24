#pragma once
#include <UnitOffice/Excel.Core/Row.h>

#include "../Presentation/Form/FormButtonLayoutDesc.p.h"
#include "../Definitions/Personnel.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Presentation/Framework/Style/StyleTraits.h"

#include <string_view>

namespace unitoffice::personaleventsbuilder::core::presentation::table {
    struct TableHeader {};
}

namespace unitoffice::personaleventsbuilder::core::presentation::framework::style {
    template<>
    struct StyleTraits<form::FormFieldLayoutDesc> {
        static constexpr Style defaults{ .width = 1, .height = 3 };
    };

    template<>
    struct StyleTraits<form::FormButtonLayoutDesc> {
        static constexpr Style defaults{ .width = 1, .height = 1 };
    };

    template<>
    struct StyleTraits<table::TableColumnLayoutDesc> {
        static constexpr Style defaults{ .width = 2, .height = 1 };
        static constexpr StyleRule<table::TableColumnLayoutDesc> rules[] = {
            { definitions::Personnel::Columns::fullName, { .width = 4 } },
            { definitions::Personnel::Columns::position, { .width = 4 } },
        };

        static constexpr std::wstring_view Key(const table::TableColumnLayoutDesc& tableColumnLayoutDesc) {
            return tableColumnLayoutDesc.source.ResultName();
        }
    };

    template<>
    struct StyleTraits<excel::core::Row> {
        static constexpr Style defaults{ .height = 6 };
    };

    template<>
    struct StyleTraits<table::TableHeader> {
        static constexpr Style defaults{ .height = 5 };
    };
}