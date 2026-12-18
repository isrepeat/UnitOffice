#pragma once
#include <UnitOffice/Reflaction.Core/Accessor.h>

#include "Operations/Replace.h"
#include "Operations/Append.h"

#include <type_traits>
#include <stdexcept>
#include <concepts>
#include <utility>
#include <vector>

namespace unitoffice::datatransfer::core {
    template<class TSource, class TOperation, class TTarget>
    struct TransferTraits;

    namespace details {
        template<class T>
        struct Element {
            T value;
        };

        template<class T>
        using ElementAccessor_t = reflaction::core::Accessor<Element<T>, reflaction::core::Path<T Element<T>::*>>;
    }

    namespace concepts {
        template<class TSource, class TOperation, class TAccessor>
        concept Executable = requires(const TSource& source, const TOperation& operation, TAccessor& target) {
            { TransferTraits<TSource, TOperation, typename TAccessor::Value_t>::Execute(source, operation, target) } -> std::same_as<void>;
        };

        template<class TSource, class TTarget, class TOperation = operations::Replace>
        concept Transferable = !std::is_const_v<TTarget> && Executable<TSource, TOperation, details::ElementAccessor_t<TTarget>>;
    }

    template<class T>
    struct TransferTraits<T, operations::Replace, T> {
        template<class TObject, class TPath>
            requires (reflaction::core::concepts::WritablePath<TPath, TObject> ||
                (reflaction::core::concepts::ReferenceablePath<TPath, TObject> && std::is_copy_constructible_v<T> && std::is_swappable_v<T>))
        static void Execute(const T& source, const operations::Replace&, reflaction::core::Accessor<TObject, TPath>& target) {
            if constexpr (!reflaction::core::concepts::WritablePath<TPath, TObject>) {
                T replacement{ source };
                using std::swap;
                swap(target.Ref(), replacement);
            } else if (!target.Set(source)) {
                throw std::runtime_error("Transfer target rejected replacement");
            }
        }
    };

    template<class TSource, class TTarget>
        requires (!std::same_as<TSource, TTarget> && concepts::Transferable<TSource, TTarget> && std::default_initializable<TTarget>)
    struct TransferTraits<std::vector<TSource>, operations::Replace, std::vector<TTarget>> {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::WritablePath<TPath, TObject>
        static void Execute(const std::vector<TSource>& source, const operations::Replace& operation, reflaction::core::Accessor<TObject, TPath>& target) {
            std::vector<TTarget> replacement;
            replacement.reserve(source.size());
            for (const TSource& item : source) {
                details::Element<TTarget> element{};
                details::ElementAccessor_t<TTarget> accessor = reflaction::core::Bind(element, &details::Element<TTarget>::value);
                TransferTraits<TSource, operations::Replace, TTarget>::Execute(item, operation, accessor);
                replacement.push_back(std::move_if_noexcept(element.value));
            }
            if (!target.Set(std::move(replacement))) {
                throw std::runtime_error("Transfer target rejected collection");
            }
        }
    };

    template<class T>
    struct TransferTraits<T, operations::Append, std::vector<T>> {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::ReferenceablePath<TPath, TObject>
        static void Execute(const T& source, const operations::Append&, reflaction::core::Accessor<TObject, TPath>& target) {
            target.Ref().push_back(source);
        }
    };

    template<class T>
    struct TransferTraits<std::vector<T>, operations::Append, std::vector<T>> {
        template<class TObject, class TPath>
            requires reflaction::core::concepts::ReferenceablePath<TPath, TObject>
        static void Execute(const std::vector<T>& source, const operations::Append&, reflaction::core::Accessor<TObject, TPath>& target) {
            std::vector<T>& collection = target.Ref();
            if (&source == &collection) {
                const std::vector<T> copy = source;
                collection.insert(collection.end(), copy.begin(), copy.end());
            } else {
                collection.insert(collection.end(), source.begin(), source.end());
            }
        }
    };
}