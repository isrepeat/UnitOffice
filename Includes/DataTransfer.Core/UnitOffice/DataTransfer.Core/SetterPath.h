#pragma once
#include "Operations/SetterOperation.h"

#include <functional>
#include <concepts>

namespace unitoffice::datatransfer::core {
    template<class TProperty, class TRestoreFn>
    struct SetterPath {
        using Root_t = typename TProperty::Root_t;
        using Value_t = typename TProperty::Value_t;

        TProperty property;
        TRestoreFn restoreFn;

        template<class TValue>
            requires std::same_as<TValue, Value_t>
        auto Prepare(const TValue& value, Root_t& object) const {
            return operations::SetterOperation{
                object,
                std::invoke(this->property.getter, object),
                value,
                this->property.setter,
                this->restoreFn
            };
        }
    };

    template<class TProperty, class TRestoreFn>
        requires (TProperty::computed && TProperty::writable)
    constexpr auto setter(TProperty property, TRestoreFn restoreFn) {
        return SetterPath<TProperty, TRestoreFn>{ property, restoreFn };
    }
}