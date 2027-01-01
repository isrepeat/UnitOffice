#pragma once
#include <coroutine>
#include <exception>
#include <stdexcept>
#include <optional>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::udk::async {
    namespace details {
        template<class TResult>
        struct PromiseResult {
            std::optional<TResult> value;

            void return_value(TResult value) {
                this->value.emplace(std::move(value));
            }

            TResult Take() {
                return std::move(this->value.value());
            }
        };

        template<>
        struct PromiseResult<void> {
            void return_void() noexcept {
            }

            void Take() const noexcept {
            }
        };
    } // namespace details

    // Single owner, single consumer. The awaited operation controls resumption.
    template<class TResult>
    class [[nodiscard]] CoTask {
    public:
        struct Promise;
        using promise_type = Promise;
        using Handle_t = std::coroutine_handle<Promise>;

        struct FinalAwaiter {
            bool await_ready() const noexcept {
                return false;
            }

            std::coroutine_handle<> await_suspend(Handle_t handle) const noexcept {
                return handle.promise().continuation;
            }

            void await_resume() const noexcept {
            }
        };

        struct Promise : details::PromiseResult<TResult> {
            std::exception_ptr error;
            std::coroutine_handle<> continuation = std::noop_coroutine();

            CoTask get_return_object() {
                return CoTask{ Handle_t::from_promise(*this) };
            }

            std::suspend_always initial_suspend() const noexcept {
                return {};
            }

            FinalAwaiter final_suspend() const noexcept {
                return {};
            }

            void unhandled_exception() noexcept {
                this->error = std::current_exception();
            }
        };

        CoTask(CoTask&& other) noexcept
            : handle{ std::exchange(other.handle, {}) }
            , started{ other.started }
            , consumed{ other.consumed } {
        }

        ~CoTask() {
            if (this->handle) {
                this->handle.destroy();
            }
        }

        //
        // Api
        //
        void Start() {
            this->Begin();
            this->handle.resume();
        }

        bool Done() const noexcept {
            return this->handle && this->handle.done();
        }

        TResult Result() {
            if (!this->Done() || this->consumed) {
                throw std::logic_error("Coroutine task result unavailable");
            }
            this->consumed = true;
            auto& promise = this->handle.promise();
            if (promise.error) {
                std::rethrow_exception(promise.error);
            }
            return promise.Take();
        }

        struct Awaiter {
            CoTask& coTask;

            bool await_ready() const noexcept {
                return false;
            }

            Handle_t await_suspend(std::coroutine_handle<> continuation) {
                this->coTask.Begin();
                this->coTask.handle.promise().continuation = continuation;
                return this->coTask.handle;
            }

            TResult await_resume() {
                return this->coTask.Result();
            }
        };

        Awaiter operator co_await() noexcept {
            return { *this };
        }

    private:
        explicit CoTask(Handle_t handle)
            : handle{ handle } {
        }

        void Begin() {
            if (!this->handle || this->started) {
                throw std::logic_error("Coroutine task already started");
            }
            this->started = true;
        }

    private:
        Handle_t handle;
        bool started{};
        bool consumed{};
    };
}