#pragma once
#include "Module.h"
#include "Ports.h"
#include "Task.h"

#include <functional>
#include <memory>
#include <vector>
#include <tuple>
#include <any>

namespace unitoffice::personaleventsbuilder::core::udk::pipeline {
    template<class TContract>
    struct Value;

    template<class... TContracts>
    struct Inputs {
        using Value_t = std::tuple<typename TContracts::Value_t...>;
    };

    template<class TPipeline, class TSource, class TTarget>
    struct Route;

    template<class TFunction>
    struct Pipeline {
        TFunction function;

        template<class TInput, class TSource, class TOutput, class TTarget>
        constexpr Route<Pipeline, OutputPort<TInput, TSource>, InputPort<TOutput, TTarget>> Between(
            OutputPort<TInput, TSource> source,
            InputPort<TOutput, TTarget> target
        ) const {
            return { *this, source, target };
        }

        template<class... TArgs>
        decltype(auto) Execute(TArgs&&... args) const & {
            return std::invoke(this->function, std::forward<TArgs>(args)...);
        }

        template<class... TArgs>
        void Execute(TArgs&&...) const && = delete;
    };

    template<class TContract, class TEntity>
    struct Instance {
        InputPort<TContract, TEntity> port;
        typename TEntity::Object_t& object;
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
            { std::invoke(operation, args...) } -> std::same_as<Task<typename Data<TOutput>::Value_t>>;
        };

        template<class TOutput>
        using Output_t = std::conditional_t<std::is_void_v<TOutput>, void, Value<TOutput>>;

        template<class TOutput, class TOperation, class... TArgs>
        using NodeResult_t = std::conditional_t<
            Async<TOutput, TOperation, TArgs...>,
            Task<Output_t<TOutput>>,
            Output_t<TOutput>
        >;
    } // namespace details

    class Flow {
        struct Binding {
            const void* root;
            std::any object;
        };

        std::vector<Binding> bindings;

        template<class TPort>
        const std::any& Find(TPort port) const {
            for (const auto& binding : this->bindings) {
                if (binding.root == &port.Root()) {
                    return binding.object;
                }
            }
            throw std::invalid_argument("Unbound pipeline port");
        }

    public:
        Flow() = default;
        Flow(const Flow&) = delete;
        Flow& operator=(const Flow&) = delete;

        template<class TPort, class TObject>
            requires std::same_as<typename TPort::Root_t, std::remove_const_t<TObject>>
        void Bind(TPort port, TObject& object) {
            for (const auto& binding : this->bindings) {
                if (binding.root == &port.Root()) {
                    throw std::invalid_argument("Duplicate pipeline binding");
                }
            }
            this->bindings.push_back({ &port.Root(), std::addressof(object) });
        }

        template<class TPort>
        typename TPort::Root_t& Target(TPort port) const {
            auto object = std::any_cast<typename TPort::Root_t*>(&this->Find(port));
            if (!object) {
                throw std::invalid_argument("Read-only pipeline binding");
            }
            return **object;
        }

        template<class TInput, class TOutput, class TEntity>
            requires std::is_void_v<TInput>
        Value<TOutput> Node(OutputPort<TOutput, TEntity> port) {
            const auto& binding = this->Find(port);
            using Root_t = typename TEntity::Object_t;
            if (auto object = std::any_cast<const Root_t*>(&binding)) {
                return { *this, port.Read(**object) };
            }
            return { *this, port.Read(*std::any_cast<Root_t*>(binding)) };
        }

        template<class TInput, class TOutput, class TOperation>
            requires (std::is_void_v<TInput> && std::invocable<const TOperation&>)
        details::NodeResult_t<TOutput, TOperation> Node(const TOperation& operation);

        template<class... TContracts>
        Value<Inputs<TContracts...>> Join(const Value<TContracts>&... values) {
            if (((&values.flow != this) || ...)) {
                throw std::invalid_argument("Cannot join different pipeline executions");
            }
            return { *this, { values.data... } };
        }
    };

    namespace details {
        template<class TOutput, class TOperation, class... TArgs>
        Task<Output_t<TOutput>> InvokeAsync(Flow& flow, TOperation operation, TArgs... args) {
            if constexpr (std::is_void_v<TOutput>) {
                co_await std::invoke(std::as_const(operation), std::as_const(args)...);
            } else {
                auto data = co_await std::invoke(std::as_const(operation), std::as_const(args)...);
                co_return Value<TOutput>{ flow, std::move(data) };
            }
        }

        template<class TOutput, class TOperation, class... TArgs>
        NodeResult_t<TOutput, TOperation, TArgs...> Invoke(Flow& flow, const TOperation& operation, const TArgs&... args) {
            if constexpr (Async<TOutput, TOperation, TArgs...>) {
                return InvokeAsync<TOutput>(flow, operation, args...);
            } else {
                static_assert(Sync<TOutput, TOperation, TArgs...>);
                if constexpr (std::is_void_v<TOutput>) {
                    std::invoke(operation, args...);
                } else {
                    return Value<TOutput>{ flow, std::invoke(operation, args...) };
                }
            }
        }

        template<class TOutput, class TEntity>
        Value<TOutput> Publish(OutputPort<TOutput, TEntity> output, Value<TOutput> result) {
            auto& object = result.flow.Target(output);
            pipeline::Input<TOutput>(output.entity).Write(object, std::move(result.data));
            return { result.flow, output.Read(object) };
        }

        template<class TOutput, class TEntity>
        Task<Value<TOutput>> Publish(OutputPort<TOutput, TEntity> output, Task<Value<TOutput>> result) {
            auto value = co_await result;
            co_return Publish(output, std::move(value));
        }
    } // namespace details

    template<class TInput, class TOutput, class TOperation>
        requires (std::is_void_v<TInput> && std::invocable<const TOperation&>)
    details::NodeResult_t<TOutput, TOperation> Flow::Node(const TOperation& operation) {
        return details::Invoke<TOutput>(*this, operation);
    }

    template<class TContract>
    struct Value {
        using Data_t = typename TContract::Value_t;
        Flow& flow;
        Data_t data;

        template<class TInput, class TOutput, class TEntity>
            requires (std::same_as<TInput, TContract> && std::is_void_v<TOutput>)
        void Node(InputPort<TInput, TEntity> port) const {
            port.Write(this->flow.Target(port), this->data);
        }

        template<class TInput, class TOutput, class TEntity>
            requires (std::same_as<TInput, TContract> && std::is_void_v<TOutput>)
        void Node(Instance<TInput, TEntity> instance) const {
            instance.port.Write(instance.object, this->data);
        }

        template<class TInput, class TOutput, class TOperation>
            requires (std::same_as<TInput, TContract> &&
                (details::Sync<TOutput, TOperation, Data_t> || details::Async<TOutput, TOperation, Data_t>))
        details::NodeResult_t<TOutput, TOperation, Data_t> Node(const TOperation& operation) const {
            return details::Invoke<TOutput>(this->flow, operation, this->data);
        }

        template<class TInput, class TOutput, class TIn, class TOperation, class TOut>
            requires (std::same_as<TInput, TContract> &&
                (details::Sync<TOutput, TOperation, Data_t> || details::Async<TOutput, TOperation, Data_t>) &&
                requires(const TOut& entity) { pipeline::Input<TOutput>(entity); })
        details::NodeResult_t<TOutput, TOperation, Data_t> Node(
            InputPort<TInput, TIn> input,
            const TOperation& operation,
            OutputPort<TOutput, TOut> output
        ) const {
            auto& object = this->flow.Target(input);
            this->flow.Target(output);
            input.Write(object, this->data);
            const auto& stored = dt::AsTransferPath(input.entity).Read(object);
            return details::Publish(output, details::Invoke<TOutput>(this->flow, operation, stored));
        }

        template<class TInput, class TOutput, class TFunction>
        void Node(const Pipeline<TFunction>&&) const = delete;

        template<class TInput, class TOutput, class TFunction>
            requires std::same_as<TInput, TContract>
        std::invoke_result_t<const TFunction&, const Value&> Node(const Pipeline<TFunction>& pipeline) const {
            using Result_t = decltype(pipeline.Execute(*this));
            using Expected_t = details::Output_t<TOutput>;
            static_assert(std::same_as<Result_t, Expected_t> || std::same_as<Result_t, Task<Expected_t>>);
            return pipeline.Execute(*this);
        }
    };

    // A synchronous boundary for callers that supply two objects.
    template<class TPipeline, class TSource, class TTarget>
    struct Route {
        TPipeline pipeline;
        TSource source;
        TTarget target;

        constexpr const TSource& Source() const { return this->source; }
        constexpr const TTarget& Target() const { return this->target; }

        void Execute(const typename TSource::Root_t& input, typename TTarget::Root_t& output) const {
            Flow flow;
            flow.Bind(this->source, input);
            flow.Bind(this->target, output);
            static_assert(std::is_void_v<decltype(this->pipeline.Execute(flow))>);
            this->pipeline.Execute(flow);
        }
    };
}