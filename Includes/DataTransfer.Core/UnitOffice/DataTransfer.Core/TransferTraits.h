#pragma once
#include "Operations/ReplaceOperation.h"

#include <type_traits>
#include <concepts>
#include <utility>
#include <vector>

namespace unitoffice::datatransfer::core {
    template<class TSource, class TTarget>
    struct TransferTraits {};

    namespace concepts {
        template<class T>
        concept TransferOperation = std::is_object_v<T> && std::move_constructible<T> && requires(T& operation) {
            { operation.Apply() } -> std::same_as<void>;
            { operation.Rollback() } noexcept -> std::same_as<void>;
        };

        template<class TSource, class TTarget>
        concept Transferable = requires(const TSource& source, TTarget& target) {
            { TransferTraits<TSource, TTarget>::Prepare(source, target) } -> TransferOperation;
        };
    } // namespace concepts

    template<class T>
        requires (!std::is_const_v<T> && requires { typename operations::ReplaceOperation<T>; })
    struct TransferTraits<T, T> {
        static auto Prepare(const T& source, T& target) {
            return operations::ReplaceOperation<T>{ target, source };
        }
    };

    template<class TSource, class TTarget>
        requires (!std::same_as<TSource, TTarget> && concepts::Transferable<TSource, TTarget> && std::default_initializable<TTarget>)
    struct TransferTraits<std::vector<TSource>, std::vector<TTarget>> {
        static auto Prepare(const std::vector<TSource>& source, std::vector<TTarget>& target) {
            // Собираем новый вектор отдельно, сохраняя исходную коллекцию до обмена.
            std::vector<TTarget> replacement;
            replacement.reserve(source.size());
            for (const auto& item : source) {
                TTarget result{};
                auto operation = TransferTraits<TSource, TTarget>::Prepare(item, result);
                try {
                    operation.Apply();
                } catch (...) {
                    operation.Rollback();
                    throw;
                }
                replacement.push_back(std::move_if_noexcept(result));
            }
            return operations::ReplaceOperation{ target, std::move(replacement) };
        }
    };
}