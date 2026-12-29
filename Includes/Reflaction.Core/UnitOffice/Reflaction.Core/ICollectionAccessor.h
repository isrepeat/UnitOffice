#pragma once
#include "CollectionAccessor.h"

#include <cstddef>
#include <utility>
#include <memory>

namespace unitoffice::reflaction::core {
    template<class TValue>
    class ICollectionAccessor {
    public:
        virtual ~ICollectionAccessor() = default;

        virtual std::size_t GetRowCount() const = 0;
        virtual std::size_t GetColumnCount() const = 0;
        virtual const TValue& Get(std::size_t row, std::size_t column) const = 0;
        virtual bool Set(std::size_t row, std::size_t column, const TValue& value) = 0;
        virtual bool CanWrite(std::size_t row, std::size_t column) const = 0;
    };

    template<class TCollection, class... TPaths>
    auto Erase(CollectionAccessor<TCollection, TPaths...> collectionAccessor) {
        using Accessor_t = CollectionAccessor<TCollection, TPaths...>;
        using Value_t = typename Accessor_t::Value_t;

        class CollectionAccessorImpl final : public ICollectionAccessor<Value_t> {
        public:
            explicit CollectionAccessorImpl(Accessor_t collectionAccessor)
                : collectionAccessor{ std::move(collectionAccessor) } {
            }

            std::size_t GetRowCount() const override {
                return this->collectionAccessor.GetRowCount();
            }

            std::size_t GetColumnCount() const override {
                return this->collectionAccessor.GetColumnCount();
            }

            const Value_t& Get(std::size_t row, std::size_t column) const override {
                return this->collectionAccessor.Get(row, column);
            }

            bool Set(std::size_t row, std::size_t column, const Value_t& value) override {
                return this->collectionAccessor.Set(row, column, value);
            }

            bool CanWrite(std::size_t row, std::size_t column) const override {
                return this->collectionAccessor.CanWrite(row, column);
            }

        private:
            Accessor_t collectionAccessor;
        };

        return std::shared_ptr<ICollectionAccessor<Value_t>>{ std::make_shared<CollectionAccessorImpl>(std::move(collectionAccessor)) };
    }
}