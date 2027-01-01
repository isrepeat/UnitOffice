#pragma once
#include <coroutine>
#include <stdexcept>
#include <optional>
#include <utility>

namespace unitoffice::personaleventsbuilder::core::udk::async {
    // Single waiter. Both endpoints run on the owner thread.
    template<class TValue>
    class CoEvent {
    public:
        CoEvent() = default;
        CoEvent(const CoEvent&) = delete;
        CoEvent& operator=(const CoEvent&) = delete;

        struct Awaiter {
            CoEvent& coEvent;

            bool await_ready() const noexcept {
                return false;
            }

            void await_suspend(std::coroutine_handle<> handle) {
                if (this->coEvent.pending) {
                    throw std::logic_error("Coroutine event already has a waiter");
                }
                this->coEvent.pending = handle;
                this->registered = true;
            }

            TValue await_resume() {
                this->registered = false;
                return std::move(this->coEvent.value.value());
            }

            ~Awaiter() {
                if (this->registered) {
                    this->coEvent.pending = {};
                }
            }

            bool registered{};
        };

        //
        // Api
        //
        Awaiter operator co_await() & noexcept {
            return { *this };
        }

        void Send(TValue value) {
            if (!this->pending) {
                throw std::logic_error("Coroutine event has no waiter");
            }
            this->value.emplace(std::move(value));
            std::exchange(this->pending, {}).resume();
        }

    private:
        std::coroutine_handle<> pending{};
        std::optional<TValue> value;
    };
}