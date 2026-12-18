#pragma once
#include <UnitOffice/DataTransfer.Core/TransferTraits.h>

#include "../Data/Table.h"

#include "Operations/SelectRow.h"

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core::transfers {
    template<class TRecord>
    struct AppendRecord {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::ReferenceablePath<TPath, TObject>
        static void Execute(
            const TRecord& source,
            const datatransfer::core::operations::Append&,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            target.Ref().rows.push_back(source);
        }
    };

    template<class TRecord>
    struct SelectRecord {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::WritablePath<TPath, TObject>
        static void Execute(
            const data::Table<TRecord>& source,
            const operations::SelectRow& selectRow,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            if (!target.Set(source.rows.at(selectRow.index))) {
                throw std::runtime_error("Transfer target rejected selected row");
            }
        }
    };
}

template<class TRecord>
struct unitoffice::datatransfer::core::TransferTraits<
    TRecord,
    unitoffice::datatransfer::core::operations::Append,
    unitoffice::personaleventsbuilder::core::data::Table<TRecord>
> : unitoffice::personaleventsbuilder::core::transfers::AppendRecord<TRecord> {};

template<class TRecord>
struct unitoffice::datatransfer::core::TransferTraits<
    unitoffice::personaleventsbuilder::core::data::Table<TRecord>,
    unitoffice::personaleventsbuilder::core::transfers::operations::SelectRow,
    TRecord
> : unitoffice::personaleventsbuilder::core::transfers::SelectRecord<TRecord> {};