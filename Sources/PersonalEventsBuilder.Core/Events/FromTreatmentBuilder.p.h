#pragma once
#include "../Preview/RenderContext.p.h"
#include "../Data/Events/FromTreatment.p.h"

#include "UnitOffice/PersonalEventsBuilder.Core/Data/Values.h"

namespace unitoffice::personaleventsbuilder::core::data {
    class Declensions;
}

namespace unitoffice::personaleventsbuilder::core::events {
    struct FromTreatmentBuilder {
        static data::events::FromTreatment Read(const data::EventValues& eventValues, const data::Declensions* declensions);
        static preview::RenderContext CreateRenderContext(const data::events::FromTreatment& fromTreatment);
    };
}