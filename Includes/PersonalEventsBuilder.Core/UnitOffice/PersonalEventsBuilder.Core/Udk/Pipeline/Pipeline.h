#pragma once
#include "../Async/CoTask.h"

#include "Module.h"
#include "Ports.h"

#include <functional>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core::udk::pipeline {
    template<class TContract>
    struct Value;

    template<class... TContracts>
    struct Inputs {
        using Value_t = std::tuple<typename TContracts::Value_t...>;
    };

    template<class TInput, class TOutput>
    struct Pipeline {
        using Input_t = TInput;
        using Output_t = TOutput;
    };

    namespace details {
        template<class TContract>
        struct Data {
            using Value_t = typename TContract::Value_t;
        };

        template<>
        struct Data<void> {
            using Value_t = void;
        };

        template<class TOutput, class TOperation, class... TArgs>
        concept Sync = requires(const TOperation& operation, const TArgs&... args) {
            { std::invoke(operation, args...) } -> std::same_as<typename Data<TOutput>::Value_t>;
        };

        template<class TOutput, class TOperation, class... TArgs>
        concept Async = requires(const TOperation& operation, const TArgs&... args) {
            { std::invoke(operation, args...) } -> std::same_as<async::CoTask<typename Data<TOutput>::Value_t>>;
        };

        template<class TOutput>
        using Output_t = std::conditional_t<std::is_void_v<TOutput>, void, Value<TOutput>>;

        template<class TPipeline, class... TArguments>
        using ExecuteResult_t = decltype(std::declval<TPipeline&>().Execute(std::declval<TArguments>()...));

        template<class TResult, class TOutput>
        concept ValidResult = std::same_as<TResult, Output_t<TOutput>> ||
            std::same_as<TResult, async::CoTask<Output_t<TOutput>>>;

        template<class TPipeline, class TInput, class TOutput>
        concept CompatiblePipeline =
            std::derived_from<std::remove_cv_t<TPipeline>, Pipeline<TInput, TOutput>> &&
            ((std::is_void_v<TInput> && requires(TPipeline& pipeline) {
                { pipeline.Execute() } -> ValidResult<TOutput>;
            }) || (!std::is_void_v<TInput> && requires(TPipeline& pipeline) {
                { pipeline.Execute(std::declval<Value<TInput>>()) } -> ValidResult<TOutput>;
            }));

        template<class TOutput, class TOperation, class... TArgs>
        using NodeResult_t = std::conditional_t<
            Async<TOutput, TOperation, TArgs...>,
            async::CoTask<Output_t<TOutput>>,
            Output_t<TOutput>
        >;

        template<class TOutput, class TOperation, class... TArgs>
        async::CoTask<Output_t<TOutput>> InvokeAsync(TOperation operation, TArgs... args) {
            if constexpr (std::is_void_v<TOutput>) {
                co_await std::invoke(std::as_const(operation), std::as_const(args)...);
            } else {
                auto data = co_await std::invoke(std::as_const(operation), std::as_const(args)...);
                co_return Value<TOutput>{ std::move(data) };
            }
        }

        template<class TOutput, class TOperation, class... TArgs>
        NodeResult_t<TOutput, TOperation, TArgs...> Invoke(const TOperation& operation, const TArgs&... args) {
            if constexpr (Async<TOutput, TOperation, TArgs...>) {
                return InvokeAsync<TOutput>(operation, args...);
            } else {
                static_assert(Sync<TOutput, TOperation, TArgs...>);
                if constexpr (std::is_void_v<TOutput>) {
                    std::invoke(operation, args...);
                } else {
                    return Value<TOutput>{ std::invoke(operation, args...) };
                }
            }
        }

        template<class TOutput, class TEntity>
        Value<TOutput> Publish(BoundOutputPort<TOutput, TEntity, typename TEntity::Object_t> boundOutputPort, Value<TOutput> result) {
            pipeline::Input<TOutput>(boundOutputPort.outputPort.entity).Write(boundOutputPort.object, std::move(result.data));
            return { boundOutputPort.outputPort.Read(boundOutputPort.object) };
        }

        template<class TOutput, class TEntity>
        async::CoTask<Value<TOutput>> Publish(
            BoundOutputPort<TOutput, TEntity, typename TEntity::Object_t> boundOutputPort,
            async::CoTask<Value<TOutput>> coTask
        ) {
            auto value = co_await coTask;
            co_return Publish(boundOutputPort, std::move(value));
        }
    } // namespace details

    template<class TInput, class TOutput, class TOperation>
        requires (std::is_void_v<TInput> && std::invocable<const TOperation&>)
    details::NodeResult_t<TOutput, TOperation> Node(const TOperation& operation) {
        return details::Invoke<TOutput>(operation);
    }

    template<class TInput, class TOutput, class TEntity, class TObject>
        requires std::is_void_v<TInput>
    Value<TOutput> Node(BoundOutputPort<TOutput, TEntity, TObject> boundOutputPort) {
        return { boundOutputPort.outputPort.Read(boundOutputPort.object) };
    }

    template<class TInput, class TOutput, class TPipeline>
        requires (std::is_void_v<TInput> && details::CompatiblePipeline<TPipeline, TInput, TOutput>)
    details::ExecuteResult_t<TPipeline> Node(TPipeline& pipeline) {
        return pipeline.Execute();
    }

    template<class... TContracts>
    Value<Inputs<TContracts...>> Join(const Value<TContracts>&... values) {
        return { { values.data... } };
    }

    template<class TContract>
    struct Value {
        using Data_t = typename TContract::Value_t;
        Data_t data;

        template<class TInput, class TOutput, class TEntity>
            requires (std::same_as<TInput, TContract> && std::is_void_v<TOutput>)
        void Node(BoundInputPort<TInput, TEntity> boundInputPort) const {
            boundInputPort.inputPort.Write(boundInputPort.object, this->data);
        }

        template<class TInput, class TOutput, class TOperation>
            requires (std::same_as<TInput, TContract> &&
                (details::Sync<TOutput, TOperation, Data_t> || details::Async<TOutput, TOperation, Data_t>))
        details::NodeResult_t<TOutput, TOperation, Data_t> Node(const TOperation& operation) const {
            return details::Invoke<TOutput>(operation, this->data);
        }

        template<class TInput, class TOutput, class TIn, class TOperation, class TOut>
            requires (std::same_as<TInput, TContract> &&
                (details::Sync<TOutput, TOperation, Data_t> || details::Async<TOutput, TOperation, Data_t>) &&
                requires(const TOut& entity) { pipeline::Input<TOutput>(entity); })
        details::NodeResult_t<TOutput, TOperation, Data_t> Node(
            BoundInputPort<TInput, TIn> boundInputPort,
            const TOperation& operation,
            BoundOutputPort<TOutput, TOut, typename TOut::Object_t> boundOutputPort
        ) const {
            boundInputPort.inputPort.Write(boundInputPort.object, this->data);
            const auto& stored = dt::AsTransferPath(boundInputPort.inputPort.entity).Read(boundInputPort.object);
            return details::Publish(boundOutputPort, details::Invoke<TOutput>(operation, stored));
        }

        template<class TInput, class TOutput, class TPipeline>
            requires (std::same_as<TInput, TContract> && details::CompatiblePipeline<TPipeline, TInput, TOutput>)
        details::ExecuteResult_t<TPipeline, Value<TContract>> Node(TPipeline& pipeline) const {
            return pipeline.Execute(Value{ *this });
        }
    };
}