#pragma once
#include "Accessor.h"

#include <type_traits>
#include <utility>
#include <memory>

namespace unitoffice::reflaction::core {
    template<class TValue>
    class IAccessor {
    public:
        virtual ~IAccessor() = default;

        virtual const TValue& Get() const = 0;
        virtual bool Set(const TValue& value) = 0;
        virtual bool CanWrite() const = 0;
    };

    // Стирается тип пути. Владелец объекта обеспечивает время жизни данных.
    template<class TObject, class TPath>
        requires std::is_lvalue_reference_v<decltype(std::declval<const Accessor<TObject, TPath>&>().Get())>
    auto Erase(Accessor<TObject, TPath> accessor) {
        using Accessor_t = Accessor<TObject, TPath>;
        using Value_t = typename Accessor_t::Value_t;

        class AccessorImpl final : public IAccessor<Value_t> {
        public:
            explicit AccessorImpl(Accessor_t accessor)
                : accessor{ std::move(accessor) } {
            }

            const Value_t& Get() const override {
                return this->accessor.Get();
            }

            bool Set(const Value_t& value) override {
                if constexpr (concepts::WritablePath<TPath, TObject>) {
                    return this->CanWrite() && this->accessor.Set(value);
                } else {
                    return false;
                }
            }

            bool CanWrite() const override {
                return this->accessor.CanWrite();
            }

        private:
            Accessor_t accessor;
        };

        return std::shared_ptr<IAccessor<Value_t>>{ std::make_shared<AccessorImpl>(std::move(accessor)) };
    }
}