#pragma once
#include "Accessor.h"

#include <type_traits>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include <tuple>

namespace unitoffice::reflaction::core {
    // Коллекция остаётся у владельца. Строка разрешается при каждом обращении.
    template<class TCollection, class TFirst, class... TPaths>
    class CollectionAccessor {
    public:
        using Value_t = std::remove_const_t<typename TFirst::Value_t>;
        static_assert(std::is_lvalue_reference_v<decltype(std::declval<TCollection&>().at(std::size_t{}))>);

        constexpr CollectionAccessor(TCollection& collection, TFirst first, TPaths... paths)
            : collection{ collection }
            , paths{ first, paths... } {
        }

        constexpr std::size_t GetRowCount() const {
            return this->collection.size();
        }

        constexpr std::size_t GetColumnCount() const {
            return 1 + sizeof...(TPaths);
        }

        template<std::size_t Column>
        constexpr auto At(std::size_t row) const {
            return core::Bind(this->collection.at(row), std::get<Column>(this->paths));
        }

        const Value_t& Get(std::size_t row, std::size_t column) const {
            return this->Visit(column, [this, row](const auto& path) -> const Value_t& {
                const auto accessor = core::Bind(this->collection.at(row), path);
                static_assert(std::is_same_v<decltype(accessor.Get()), const Value_t&>);
                return accessor.Get();
            });
        }

        bool Set(std::size_t row, std::size_t column, const Value_t& value) const {
            return this->Visit(column, [&](const auto& path) {
                const auto accessor = core::Bind(this->collection.at(row), path);
                if constexpr (requires { accessor.Set(value); }) {
                    return accessor.CanWrite() && accessor.Set(value);
                } else {
                    return false;
                }
            });
        }

        bool CanWrite(std::size_t row, std::size_t column) const {
            return this->Visit(column, [&](const auto& path) {
                return core::Bind(this->collection.at(row), path).CanWrite();
            });
        }

    private:
        template<std::size_t Index = 0, class TVisitor>
        decltype(auto) Visit(std::size_t column, const TVisitor& visitor) const {
            if (column == Index) {
                return visitor(std::get<Index>(this->paths));
            }
            if constexpr (Index < sizeof...(TPaths)) {
                return this->Visit<Index + 1>(column, visitor);
            } else {
                throw std::out_of_range("Invalid collection column");
            }
        }

        TCollection& collection;
        std::tuple<TFirst, TPaths...> paths;
    };

    template<class TCollection, class... TProperties>
    constexpr auto BindCollection(TCollection& collection, const TProperties&... properties) {
        return CollectionAccessor{ collection, core::AsPath(properties)... };
    }
}