#pragma once
#include <type_traits>
#include <concepts>
#include <utility>

namespace unitoffice::reflaction::core {
    template<class TObject, class TSegment>
    struct PathTraits;

    template<class TObject, class TOwner, class TValue>
        requires std::is_object_v<TValue> && requires(TObject& object, TValue TOwner::* member) { object.*member; }
    struct PathTraits<TObject, TValue TOwner::*> {
        using Value_t = TValue;
        using Member_t = TValue TOwner::*;

        static constexpr const TValue& Get(const TObject& object, Member_t member) noexcept {
            return object.*member;
        }

        static constexpr TValue& Ref(TObject& object, Member_t member) noexcept requires (!std::is_const_v<TValue>) {
            return object.*member;
        }

        template<class T>
            requires std::is_assignable_v<TValue&, T&&>
        static constexpr void Set(TObject& object, Member_t member, T&& value) {
            object.*member = std::forward<T>(value);
        }
    };

    namespace concepts {
        template<class TTraits>
        concept BorrowedView = requires { requires TTraits::isBorrowedView; };

        template<class TTraits>
        concept ReferencesElement = requires { requires TTraits::referencesElement; };

        template<class TResult>
        concept SetResult = std::same_as<TResult, void> || std::same_as<TResult, bool>;

        template<class TObject, class TSegment, class TTraits = PathTraits<TObject, TSegment>>
        concept PathSegment = requires(const TObject& object, const TSegment& segment) {
            typename TTraits::Value_t;
            requires std::is_object_v<typename TTraits::Value_t>;
            requires std::same_as<std::remove_cvref_t<decltype(TTraits::Get(object, segment))>, std::remove_cv_t<typename TTraits::Value_t>>;
            requires (!std::is_rvalue_reference_v<decltype(TTraits::Get(object, segment))>);
        };
    }
}