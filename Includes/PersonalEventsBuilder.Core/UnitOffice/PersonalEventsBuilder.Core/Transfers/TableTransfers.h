#pragma once
#include <UnitOffice/DataTransfer.Core/TransferTraits.h>

#include "Operations/SelectRow.h"

#include <stdexcept>
#include <vector>

namespace unitoffice::personaleventsbuilder::core::transfers {
    template<class TRecord>
    struct SelectRecord {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::WritablePath<TPath, TObject>
        static void Execute(
            const std::vector<TRecord>& source,
            const operations::SelectRow& selectRow,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            if (!target.Set(source.at(selectRow.index))) {
                throw std::runtime_error("Transfer target rejected selected row");
            }
        }
    };
}

template<class TRecord>
struct unitoffice::datatransfer::core::TransferTraits<
    std::vector<TRecord>,
    unitoffice::personaleventsbuilder::core::transfers::operations::SelectRow,
    TRecord
> : unitoffice::personaleventsbuilder::core::transfers::SelectRecord<TRecord> {};