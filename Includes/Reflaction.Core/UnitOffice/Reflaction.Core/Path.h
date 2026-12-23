#pragma once
#include "PathTraits.h"

#include <type_traits>
#include <stdexcept>
#include <utility>
#include <tuple>

namespace unitoffice::reflaction::core {
    namespace concepts {
        // Ссылка после временного представления должна вести к данным владельца.
        template<class TParent, class TSegment, class TObject = std::remove_const_t<typename TParent::Value_t>, class TTraits = PathTraits<TObject, TSegment>>
        concept NextSegment = PathSegment<TObject, TSegment> && (TParent::stable ||
            (TParent::borrowed && (ReferencesElement<TTraits> ||
                !std::is_reference_v<decltype(TTraits::Get(std::declval<const TObject&>(), std::declval<const TSegment&>()))>)));
    }

    namespace details {
        // Для указателя на член тип корня уже известен.
        template<class TRoot, class... TSegments>
        struct PathTypes {
            using Root_t = TRoot;
            using Segments_t = std::tuple<TSegments...>;
        };

        template<class TObject, class TValue, class... TRest>
        struct PathTypes<TValue TObject::*, TRest...> : PathTypes<TObject, TValue TObject::*, TRest...> {};

        template<class TRoot, class TSegments, std::size_t TCount>
        struct PathStep {
            using Parent_t = PathStep<TRoot, TSegments, TCount - 1>;
            using Object_t = std::remove_const_t<typename Parent_t::Value_t>;
            using Segment_t = std::tuple_element_t<TCount - 1, TSegments>;
            using Traits_t = PathTraits<Object_t, Segment_t>;
            using Value_t = typename Traits_t::Value_t;

            static_assert(concepts::NextSegment<Parent_t, Segment_t>, "Invalid or unsafe path segment");

            static constexpr decltype(auto) Get(const TRoot& root, const TSegments& segments) {
                const auto& parent = Parent_t::Get(root, segments);
                return Traits_t::Get(parent, std::get<TCount - 1>(segments));
            }

            using Result_t = decltype(Traits_t::Get(std::declval<const Object_t&>(), std::declval<const Segment_t&>()));
            static constexpr bool stable = std::is_lvalue_reference_v<Result_t>;
            static constexpr bool borrowed = concepts::BorrowedView<Traits_t>;

            static constexpr Value_t& Ref(TRoot& root, const TSegments& segments)
                requires (!std::is_const_v<Value_t>) && requires {
                    { Traits_t::Ref(Parent_t::Ref(root, segments), std::get<TCount - 1>(segments)) } -> std::same_as<Value_t&>;
                } {
                return Traits_t::Ref(Parent_t::Ref(root, segments), std::get<TCount - 1>(segments));
            }

            template<class T>
            static constexpr decltype(auto) Set(TRoot& root, const TSegments& segments, T&& value)
                requires requires {
                    { Traits_t::Set(Parent_t::Ref(root, segments), std::get<TCount - 1>(segments), std::forward<T>(value)) } -> concepts::SetResult;
                } {
                return Traits_t::Set(Parent_t::Ref(root, segments), std::get<TCount - 1>(segments), std::forward<T>(value));
            }
        };

        template<class TRoot, class TSegments>
        struct PathStep<TRoot, TSegments, 0> {
            using Value_t = TRoot;
            static constexpr bool stable = true;
            static constexpr bool borrowed = false;

            static constexpr const TRoot& Get(const TRoot& root, const TSegments&) {
                return root;
            }

            static constexpr TRoot& Ref(TRoot& root, const TSegments&) requires (!std::is_const_v<TRoot>) {
                return root;
            }
        };

        template<class T>
        constexpr void ValidateSegment(const T& segment) {
            if constexpr (std::is_member_object_pointer_v<T>) {
                if (!segment) {
                    throw std::invalid_argument("Null member in path");
                }
            }
        }
    }

    template<class TFirst, class... TRest>
    class Path {
        using Types_t = details::PathTypes<TFirst, TRest...>;
        using Segments_t = typename Types_t::Segments_t;
        using Step_t = details::PathStep<typename Types_t::Root_t, Segments_t, std::tuple_size_v<Segments_t>>;

    public:
        using Root_t = typename Types_t::Root_t;
        using Value_t = typename Step_t::Value_t;

        template<class... TSegments>
            requires std::same_as<Segments_t, std::tuple<TSegments...>>
        constexpr explicit Path(TSegments... segments)
            : segments{ segments... } {
            (details::ValidateSegment(segments), ...);
        }

        //
        // Api
        //
        constexpr decltype(auto) Get(const Root_t& root) const {
            return Step_t::Get(root, this->segments);
        }

        constexpr Value_t& Get(Root_t& root) const
            requires requires(const Segments_t& segments) { Step_t::Ref(root, segments); } {
            return this->Ref(root);
        }

        const Value_t& Get(const Root_t&&) const = delete;

        constexpr Value_t& Ref(Root_t& root) const
            requires requires(const Segments_t& segments) { Step_t::Ref(root, segments); } {
            return Step_t::Ref(root, this->segments);
        }

        template<class T>
        constexpr decltype(auto) Set(Root_t& root, T&& value) const
            requires requires(const Segments_t& segments) { Step_t::Set(root, segments, std::forward<T>(value)); } {
            return Step_t::Set(root, this->segments, std::forward<T>(value));
        }

        template<class TSegment>
            requires concepts::NextSegment<Step_t, TSegment>
        constexpr auto operator/(TSegment segment) const {
            return std::make_from_tuple<Path<TFirst, TRest..., TSegment>>(std::tuple_cat(this->segments, std::tuple<TSegment>{ segment }));
        }

        template<class... TTail>
            requires std::same_as<std::remove_const_t<Value_t>, typename Path<TTail...>::Root_t> &&
                concepts::NextSegment<Step_t, std::tuple_element_t<0, typename Path<TTail...>::Segments_t>>
        constexpr auto operator/(const Path<TTail...>& tail) const {
            return std::apply([this](const auto&... segment) {
                return (*this / ... / segment);
            }, tail.segments);
        }

        // Остаток пути относительно указанного вложенного объекта.
        template<class... TPrefix>
        constexpr auto RelativeTo(const Path<TPrefix...>& prefix) const {
            constexpr auto offset = std::tuple_size_v<typename Path<TPrefix...>::Segments_t>;
            static_assert(offset < std::tuple_size_v<Segments_t>, "Expected a proper path prefix");
            const bool matches = [&]<std::size_t... TIndices>(std::index_sequence<TIndices...>) {
                return ((std::get<TIndices>(this->segments) == std::get<TIndices>(prefix.segments)) && ...);
            }(std::make_index_sequence<offset>{});
            if (!matches) {
                throw std::invalid_argument("Mismatched path prefix");
            }
            using Owner_t = std::remove_const_t<typename Path<TPrefix...>::Value_t>;
            return [&]<std::size_t... TIndices>(std::index_sequence<TIndices...>) {
                using First_t = std::tuple_element_t<offset, Segments_t>;
                if constexpr (std::is_member_object_pointer_v<First_t>) {
                    return core::Path{ std::get<offset + TIndices>(this->segments)... };
                } else {
                    return Path<Owner_t, std::tuple_element_t<offset + TIndices, Segments_t>...>{ std::get<offset + TIndices>(this->segments)... };
                }
            }(std::make_index_sequence<std::tuple_size_v<Segments_t> - offset>{});
        }

    private:
        template<class, class...>
        friend class Path;

        Segments_t segments;
    };

    template<class TFirst, class... TRest>
        requires std::is_member_object_pointer_v<TFirst>
    Path(TFirst, TRest...) -> Path<TFirst, TRest...>;
}