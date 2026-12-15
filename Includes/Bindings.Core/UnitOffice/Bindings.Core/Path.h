#pragma once
#include <type_traits>
#include <utility>

namespace unitoffice::bindings::core {
    namespace details {
        template<class TMember, class TOwner>
        consteval auto Owner(TMember TOwner::*) {
            return std::type_identity<TOwner>{};
        }
    }

    template<class TRoot>
    struct Root {
        using Root_t = TRoot;
        using Value_t = TRoot;

        constexpr TRoot& Get(TRoot& value) const noexcept {
            return value;
        }

        constexpr const TRoot& Get(const TRoot& value) const noexcept {
            return value;
        }

        const TRoot& Get(const TRoot&&) const = delete;
    };

    template<class TRoot>
    consteval auto root() {
        return Root<TRoot>{};
    }

    template<class TPrefix, class TMember>
    struct MemberPath {
        using Root_t = typename TPrefix::Root_t;
        using Value_t = std::remove_reference_t<decltype((std::declval<typename TPrefix::Value_t&>().*std::declval<TMember>()))>;

        TPrefix prefix;
        TMember member;

        constexpr Value_t& Get(Root_t& root) const noexcept {
            auto& parent = this->prefix.Get(root);
            const auto pointer = this->member;
            return parent.*pointer;
        }

        constexpr const Value_t& Get(const Root_t& root) const noexcept {
            auto& parent = this->prefix.Get(root);
            const auto pointer = this->member;
            return parent.*pointer;
        }

        const Value_t& Get(const Root_t&&) const = delete;

        template<class TValue>
        constexpr void Set(Root_t& root, TValue&& value) const
            noexcept(std::is_nothrow_assignable_v<Value_t&, TValue&&>)
            requires std::is_assignable_v<Value_t&, TValue&&> {
            this->Get(root) = std::forward<TValue>(value);
        }
    };

    template<class TPrefix, class TMember, class TOwner>
        requires std::is_object_v<TMember> && std::is_same_v<std::remove_cv_t<typename TPrefix::Value_t>, TOwner>
    consteval auto operator/(TPrefix prefix, TMember TOwner::*member) {
        if (member == nullptr) {
            throw "Null member in binding path";
        }
        return MemberPath<TPrefix, decltype(member)>{ prefix, member };
    }

    // Значение пути входит в тип обработчика, поэтому ему не нужно хранить контекст.
    template<auto Route>
    struct StaticPath {
        using Root_t = typename decltype(Route)::Root_t;
        using Value_t = typename decltype(Route)::Value_t;

        template<class T>
        constexpr decltype(auto) Get(T& value) const noexcept {
            return Route.Get(value);
        }

        template<class TValue>
        constexpr void Set(Root_t& root, TValue&& value) const
            noexcept(std::is_nothrow_assignable_v<Value_t&, TValue&&>)
            requires std::is_assignable_v<Value_t&, TValue&&> {
            Route.Set(root, std::forward<TValue>(value));
        }
    };

    template<auto First, auto... Rest>
    struct Path : StaticPath<((core::root<typename decltype(details::Owner(First))::type>() / First) / ... / Rest)> {
    };

    template<auto First, auto... Rest>
    consteval auto path() {
        return Path<First, Rest...>{};
    }
}