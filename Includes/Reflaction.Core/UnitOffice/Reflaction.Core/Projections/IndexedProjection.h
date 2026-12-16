#pragma once
#include "../Schema.h"

#include <stdexcept>
#include <algorithm>
#include <span>

namespace unitoffice::reflaction::core::projections {
    template<class TRoot, class TValue>
    class IndexedProjection {
    public:
        template<class... TFields>
        IndexedProjection(const Schema<TRoot, TFields...>& schema, std::span<const std::wstring_view> names) {
            // Внешний порядок значений определяется один раз для всех экземпляров модели.
            for (const auto name : schema.Names()) {
                const auto first = std::find(names.begin(), names.end(), name);
                if (first == names.end()) {
                    throw std::invalid_argument("Missing projection name");
                }
                if (std::find(first + 1, names.end(), name) != names.end()) {
                    throw std::invalid_argument("Duplicate projection name");
                }
                auto result = schema.template Resolve<TValue>(name);
                if (std::holds_alternative<BindingError>(result)) {
                    throw std::invalid_argument("Incompatible projection field");
                }

                const auto index = static_cast<std::size_t>(first - names.begin());
                auto& binding = std::get<0>(result);
                this->canRead = this->canRead && binding.CanWrite();
                this->minSize = std::max(this->minSize, index + 1);
                this->entries.push_back({ index, std::move(binding) });
            }
        }

        //
        // Api
        //
        std::size_t Index(std::size_t field) const {
            return this->entries.at(field).index;
        }

        bool CanRead() const noexcept {
            return this->canRead;
        }

        TRoot Read(std::span<const TValue> values) const {
            this->CheckSize(values.size());
            if (!this->canRead) {
                throw std::logic_error("Read-only target");
            }
            TRoot root{};
            for (const auto& entry : this->entries) {
                if (!entry.binding.Set(root, values[entry.index])) {
                    throw std::invalid_argument("Projection value rejected");
                }
            }
            return root;
        }

        void Write(const TRoot& root, std::span<TValue> values) const {
            this->CheckSize(values.size());
            for (const auto& entry : this->entries) {
                values[entry.index] = entry.binding.Get(root);
            }
        }

    private:
        struct Entry {
            std::size_t index;
            Binding<TRoot, TValue> binding;
        };

        void CheckSize(std::size_t size) const {
            if (size < this->minSize) {
                throw std::out_of_range("Insufficient projection values");
            }
        }

    private:
        bool canRead{ true };
        std::size_t minSize{};
        std::vector<Entry> entries;
    };
}