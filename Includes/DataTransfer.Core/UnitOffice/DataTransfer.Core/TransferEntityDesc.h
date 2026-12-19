#pragma once
#include "TransferEntityDescBase.h"

namespace unitoffice::datatransfer::core {
    template<class TObject>
    struct TransferEntityDesc : TransferEntityDescBase<TransferEntityDesc<TObject>, TObject> {};
}