#pragma once
#include "../Contracts/IPersonal.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Ports.h"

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
            static constexpr auto inPerson = udk::pipeline::Input<contracts::IPersonal>(Entities::person);
            static constexpr auto inReportAuthor = udk::pipeline::Input<contracts::IPersonal>(Entities::reportAuthor);
        };

        struct Outputs {
            static constexpr auto outPerson = udk::pipeline::Output<contracts::IPersonal>(Entities::person);
            static constexpr auto outReportAuthor = udk::pipeline::Output<contracts::IPersonal>(Entities::reportAuthor);
            static constexpr auto outReport = udk::pipeline::Output<contracts::IReport>(Entities::report);
        };
    };
}