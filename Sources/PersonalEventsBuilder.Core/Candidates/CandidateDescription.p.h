#pragma once
#include "UnitOffice/PersonalEventsBuilder.Core/Enums/CandidateGroup.h"

#include "../DataSources/SourceDescription.p.h"

namespace unitoffice::personaleventsbuilder::core {
    template<class TSource>
    struct CandidateGroupSpec {
        using Object_t = typename TSource::Object_t;

        enums::CandidateGroup id;
        const TSource& source;
    };
}