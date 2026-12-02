#pragma once

namespace unitoffice::personaleventsbuilder::core::model {
    enum FormFeature : int {
        None = 0,
        SourcePlace = 1,
        DestinationPlace = 2,
        EventPlace = 4,
        ArrivalDate = 8,
        DepartureTerm = 16,
        StatusChangeDate = 32,
        AdditionalDocuments = 64,
    };
}