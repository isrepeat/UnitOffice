#pragma once
#include <coroutine>
#include <exception>
#include <stdexcept>
#include <optional>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::udk::pipeline {
    namespace details {
        template<class TValue>
        struct Result {
            std::optional<TValue> value;

            void return_value(TValue value) {
                this->value.emplace(std::move(value));
            }

            TValue Take() {
                return std::move(this->value.value());
            }
        };

        template<>
        struct Result<void> {
            void return_void() noexcept {}
            void Take() const noexcept {}
        };
    } // namespace details

    // Single owner, single consumer. The awaited operation controls resumption.
    template<class TValue>
    class [[nodiscard]] Task {
    public:
        struct promise_type;
        using Handle_t = std::coroutine_handle<promise_type>;

        struct promise_type : details::Result<TValue> {
            std::exception_ptr error;
            std::coroutine_handle<> continuation = std::noop_coroutine();

            Task get_return_object() {
                return Task{ Handle_t::from_promise(*this) };
            }

            std::suspend_always initial_suspend() const noexcept { return {}; }

            struct Final {
                bool await_ready() const noexcept { return false; }
                std::coroutine_handle<> await_suspend(Handle_t handle) const noexcept {
                    return handle.promise().continuation;
                }
                void await_resume() const noexcept {}
            };

            Final final_suspend() const noexcept { return {}; }

            void unhandled_exception() noexcept {
                this->error = std::current_exception();
            }
        };

        Task(Task&& other) noexcept : handle{ std::exchange(other.handle, {}) }, started{ other.started }, consumed{ other.consumed } {}

        ~Task() {
            if (this->handle) {
                this->handle.destroy();
            }
        }

        void Start() {
            this->Begin();
            this->handle.resume();
        }

        bool Done() const noexcept {
            return this->handle && this->handle.done();
        }

        TValue Result() {
            if (!this->Done() || this->consumed) {
                throw std::logic_error("Pipeline task result unavailable");
            }
            this->consumed = true;
            auto& promise = this->handle.promise();
            if (promise.error) {
                std::rethrow_exception(promise.error);
            }
            return promise.Take();
        }

        bool await_ready() const noexcept { return false; }

        Handle_t await_suspend(std::coroutine_handle<> continuation) {
            this->Begin();
            this->handle.promise().continuation = continuation;
            return this->handle;
        }

        TValue await_resume() { return this->Result(); }

    private:
        explicit Task(Handle_t handle) : handle{ handle } {}

        void Begin() {
            if (!this->handle || this->started) {
                throw std::logic_error("Pipeline task already started");
            }
            this->started = true;
        }

        Handle_t handle;
        bool started{};
        bool consumed{};
    };
}