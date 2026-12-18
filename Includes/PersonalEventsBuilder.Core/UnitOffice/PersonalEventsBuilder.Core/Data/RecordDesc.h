#pragma once
#include <UnitOffice/DataTransfer.Core/TransferEntityDescBase.h>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    struct RecordDesc : datatransfer::core::TransferEntityDescBase<RecordDesc<TRecord>, TRecord> {
    };
}