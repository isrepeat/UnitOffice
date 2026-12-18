#pragma once
#include "Operations/AppendOperation.h"
#include "TransferPath.h"

#include <concepts>
#include <vector>

namespace unitoffice::datatransfer::core {
    template<class TPath>
    struct AppendPath {
        using Root_t = typename TPath::Root_t;
        using Item_t = typename TPath::Value_t::value_type;

        TPath destination;

        auto Prepare(const std::vector<Item_t>& items, Root_t& object) const {
            return operations::AppendOperation<Item_t>{ this->destination.Get(object), items };
        }

        template<class T>
            requires std::same_as<T, Item_t>
        auto Prepare(const T& item, Root_t& object) const {
            return operations::AppendOperation<Item_t>{ this->destination.Get(object), { item } };
        }
    };

    template<class TDesc, class TPath>
    constexpr auto append(TransferPath<TDesc, TPath> target) {
        return TransferPath<TDesc, AppendPath<TPath>>{ target.desc, { target.path } };
    }
}