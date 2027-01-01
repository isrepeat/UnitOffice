#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>

#include <type_traits>
#include <stdexcept>
#include <concepts>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::udk::pipeline {
    namespace dt = datatransfer::core;

    namespace concepts {
        template<class TContract, class TEntity>
        concept Compatible = requires(const TEntity& entity) {
            requires std::same_as<typename decltype(dt::AsTransferPath(entity).path)::Value_t, typename TContract::Value_t>;
        };
    } // namespace concepts

    template<class TContract, class TEntity>
        requires concepts::Compatible<TContract, TEntity>
    struct Port {
        using Contract_t = TContract;
        using Root_t = typename TEntity::Object_t;
        const TEntity& entity;

        constexpr const auto& Root() const {
            return *dt::AsTransferPath(this->entity).desc;
        }
    };

    template<class TContract, class TEntity>
    struct OutputPort : Port<TContract, TEntity> {
        constexpr decltype(auto) Read(const typename TEntity::Object_t& object) const {
            return dt::AsTransferPath(this->entity).Bind(object).Get();
        }
    };

    template<class TContract, class TEntity>
    struct InputPort : Port<TContract, TEntity> {
        template<class TValue>
        constexpr void Write(typename TEntity::Object_t& object, TValue&& value) const {
            if (!dt::AsTransferPath(this->entity).Bind(object).Set(std::forward<TValue>(value))) {
                throw std::runtime_error("Pipeline port rejected the value");
            }
        }
    };

    template<class TContract, class TEntity>
        requires concepts::Compatible<TContract, TEntity>
    constexpr OutputPort<TContract, std::remove_const_t<TEntity>> Output(TEntity& entity) {
        return { { entity } };
    }

    template<class TContract, class TEntity>
        requires concepts::Compatible<TContract, TEntity> &&
            reflaction::core::concepts::WritablePath<
                decltype(dt::AsTransferPath(std::declval<TEntity&>()).path),
                typename TEntity::Object_t
            >
    constexpr InputPort<TContract, std::remove_const_t<TEntity>> Input(TEntity& entity) {
        return { { entity } };
    }
}