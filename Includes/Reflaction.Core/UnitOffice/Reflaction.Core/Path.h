#pragma once
#include <type_traits>
#include <stdexcept>
#include <utility>
#include <tuple>

namespace unitoffice::reflaction::core {
    namespace details {
        template<class T>
        struct Owner;

        template<class T, class TObject>
        struct Owner<T TObject::*> {
            using Type_t = TObject;
        };
    } // namespace details

    template<class TFirst, class... TRest>
    class Path {
    public:
        using Root_t = typename details::Owner<TFirst>::Type_t;
        using Value_t = std::remove_reference_t<decltype(
            ((std::declval<Root_t&>().*std::declval<TFirst>()) .* ... .* std::declval<TRest>())
        )>;

        constexpr explicit Path(TFirst first, TRest... rest)
            : members{ first, rest... } {
            static_assert(std::is_member_object_pointer_v<TFirst> && (std::is_member_object_pointer_v<TRest> && ...));
            if (!first || ((!rest) || ...)) {
                throw std::invalid_argument("Null member in path");
            }
        }

        //
        // Api
        //
        constexpr Value_t& Get(Root_t& root) const noexcept {
            return this->Access(root);
        }

        constexpr const Value_t& Get(const Root_t& root) const noexcept {
            return this->Access(root);
        }

        const Value_t& Get(const Root_t&&) const = delete;

        constexpr Value_t& Ref(Root_t& root) const noexcept requires (!std::is_const_v<Value_t>) {
            return this->Get(root);
        }

        template<class T>
        constexpr void Set(Root_t& root, T&& value) const
            requires std::is_assignable_v<Value_t&, T&&> {
            this->Get(root) = std::forward<T>(value);
        }

        template<class T, class TOwner>
        constexpr Path<TFirst, TRest..., T TOwner::*> operator/(T TOwner::* member) const {
            return *this / Path<T TOwner::*>{ member };
        }

        template<class TNext, class... TTail>
        constexpr Path<TFirst, TRest..., TNext, TTail...> operator/(const Path<TNext, TTail...>& tail) const {
            return std::make_from_tuple<Path<TFirst, TRest..., TNext, TTail...>>(std::tuple_cat(this->members, tail.members));
        }

        // Остаток пути относительно указанного вложенного объекта.
        template<class... TPrefix>
        constexpr auto RelativeTo(const Path<TPrefix...>& prefix) const {
            constexpr auto offset = sizeof...(TPrefix);
            static_assert(offset <= sizeof...(TRest), "Expected a proper path prefix");
            const bool matches = [&]<std::size_t... I>(std::index_sequence<I...>) {
                return ((std::get<I>(this->members) == std::get<I>(prefix.members)) && ...);
            }(std::index_sequence_for<TPrefix...>{});
            if (!matches) {
                throw std::invalid_argument("Mismatched path prefix");
            }
            return [&]<std::size_t... I>(std::index_sequence<I...>) {
                return unitoffice::reflaction::core::Path{ std::get<offset + I>(this->members)... };
            }(std::make_index_sequence<1 + sizeof...(TRest) - offset>{});
        }

    private:
        template<class, class...>
        friend class Path;

        template<class T>
        constexpr decltype(auto) Access(T& root) const noexcept {
            return std::apply([&root](TFirst first, TRest... rest) -> decltype(auto) {
                return ((root.*first) .* ... .* rest);
            }, this->members);
        }

    private:
        std::tuple<TFirst, TRest...> members;
    };
}