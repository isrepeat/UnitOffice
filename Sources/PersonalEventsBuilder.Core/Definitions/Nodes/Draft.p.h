#pragma once
#include "../Contracts/IPersonal.p.h"

namespace unitoffice::personaleventsbuilder::core::definitions::nodes {
    namespace dt = datatransfer::core;

    struct Draft {
        struct Entities {
            static constexpr dt::TransferEntityDesc<data::EventData> draft{};
            static constexpr auto person = draft / &data::EventData::person;
            static constexpr auto report = draft / &data::EventData::report;
            static constexpr auto reportAuthor = report / &data::Report::author;
        };

        struct Inputs {
            static constexpr auto inPerson = contracts::IPersonal{ .entity = Entities::person };
            static constexpr auto inReportAuthor = contracts::IPersonal{ .entity = Entities::reportAuthor };
        };

        struct Outputs {
            static constexpr auto outPerson = contracts::IPersonal{ .entity = Entities::person };
            static constexpr auto outReportAuthor = contracts::IPersonal{ .entity = Entities::reportAuthor };
            static constexpr auto& outReport = Entities::report;
        };
    };
}