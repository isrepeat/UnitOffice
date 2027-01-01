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
        using RootDesc_t = std::remove_pointer_t<decltype(dt::AsTransferPath(std::declval<const TEntity&>()).desc)>;

        const TEntity& entity;

        constexpr const RootDesc_t& Root() const {
            return *dt::AsTransferPath(this->entity).desc;
        }
    };

    template<class TContract, class TEntity>
    struct OutputPort : Port<TContract, TEntity> {
        using ReadResult_t = decltype(dt::AsTransferPath(std::declval<const TEntity&>()).Read(std::declval<const typename TEntity::Object_t&>()));

        constexpr ReadResult_t Read(const typename TEntity::Object_t& object) const {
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

    template<class TContract, class TEntity, class TObject>
    struct BoundOutputPort {
        OutputPort<TContract, TEntity> outputPort;
        TObject& object;
    };

    template<class TContract, class TEntity>
    struct BoundInputPort {
        InputPort<TContract, TEntity> inputPort;
        typename TEntity::Object_t& object;
    };

    template<class TObject, class TContract, class TEntity>
        requires std::same_as<std::remove_const_t<TObject>, typename TEntity::Object_t>
    constexpr BoundOutputPort<TContract, TEntity, TObject> operator>>(TObject& object, OutputPort<TContract, TEntity> outputPort) {
        return { outputPort, object };
    }

    template<class TContract, class TEntity, class TObject>
        requires std::same_as<TObject, typename TEntity::Object_t>
    constexpr BoundInputPort<TContract, TEntity> operator>>(InputPort<TContract, TEntity> inputPort, TObject& object) {
        return { inputPort, object };
    }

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