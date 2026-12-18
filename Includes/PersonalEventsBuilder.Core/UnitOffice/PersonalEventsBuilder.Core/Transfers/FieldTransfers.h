#pragma once
#include <UnitOffice/DataTransfer.Core/TransferTraits.h>

#include "../Data/Field.h"

#include <stdexcept>

namespace unitoffice::personaleventsbuilder::core::transfers {
    template<class TValue>
    struct CopyField {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::ReferenceablePath<TPath, TObject>
        static void Execute(
            const data::Field<TValue>& source,
            const datatransfer::core::operations::Replace&,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            target.Ref().SetValue(source.GetValue());
        }
    };

    template<class TValue>
    struct WriteField {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::ReferenceablePath<TPath, TObject>
        static void Execute(
            const TValue& source,
            const datatransfer::core::operations::Replace&,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            target.Ref().SetValue(source);
        }
    };

    template<class TValue>
    struct ReadField {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::WritablePath<TPath, TObject>
        static void Execute(
            const data::Field<TValue>& source,
            const datatransfer::core::operations::Replace&,
            reflaction::core::Accessor<TObject, TPath>& target
        ) {
            if (!target.Set(source.GetValue())) {
                throw std::runtime_error("Transfer target rejected field value");
            }
        }
    };
}

template<class TValue>
struct unitoffice::datatransfer::core::TransferTraits<
    unitoffice::personaleventsbuilder::core::data::Field<TValue>,
    unitoffice::datatransfer::core::operations::Replace,
    unitoffice::personaleventsbuilder::core::data::Field<TValue>
> : unitoffice::personaleventsbuilder::core::transfers::CopyField<TValue> {};

template<class TValue>
struct unitoffice::datatransfer::core::TransferTraits<
    TValue,
    unitoffice::datatransfer::core::operations::Replace,
    unitoffice::personaleventsbuilder::core::data::Field<TValue>
> : unitoffice::personaleventsbuilder::core::transfers::WriteField<TValue> {};

template<class TValue>
struct unitoffice::datatransfer::core::TransferTraits<
    unitoffice::personaleventsbuilder::core::data::Field<TValue>,
    unitoffice::datatransfer::core::operations::Replace,
    TValue
> : unitoffice::personaleventsbuilder::core::transfers::ReadField<TValue> {};