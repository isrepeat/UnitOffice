#pragma once
#include <UnitOffice/DataTransfer.Core/TransferEntityDescBase.h>

#include "../Transfers/FieldTransfers.h"

#include "Field.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TValue>
    struct FieldDesc : datatransfer::core::TransferEntityDescBase<FieldDesc<TValue>, Field<TValue>> {
    };
}