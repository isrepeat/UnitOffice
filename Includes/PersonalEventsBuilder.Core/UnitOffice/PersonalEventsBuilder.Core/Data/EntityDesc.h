#pragma once
#include <UnitOffice/DataTransfer.Core/TransferEntityDescBase.h>

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TObject>
    struct EntityDesc : datatransfer::core::TransferEntityDescBase<EntityDesc<TObject>, TObject> {
    };
}