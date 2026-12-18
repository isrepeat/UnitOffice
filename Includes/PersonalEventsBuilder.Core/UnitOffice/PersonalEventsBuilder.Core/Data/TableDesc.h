#pragma once
#include <UnitOffice/DataTransfer.Core/TransferEntityDescBase.h>

#include "../Transfers/TableTransfers.h"

#include "Table.h"

namespace unitoffice::personaleventsbuilder::core::data {
    template<class TRecord>
    struct TableDesc : datatransfer::core::TransferEntityDescBase<TableDesc<TRecord>, Table<TRecord>> {
    };
}