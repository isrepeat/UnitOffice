#pragma once
#include <unordered_map>
#include <type_traits>
#include <stdexcept>
#include <memory>
#include <any>

namespace unitoffice::datatransfer::core::details {
    struct Bindings {
        template<class TDesc, class TObject>
        void Bind(const TDesc& desc, TObject& object, bool replace) {
            static_assert(std::is_same_v<std::remove_const_t<TObject>, typename TDesc::Object_t>, "Unexpected participant type");
            const auto key = std::addressof(desc);
            const auto [it, inserted] = this->objects.try_emplace(key, std::addressof(object));
            if (!inserted) {
                if (!replace) {
                    throw std::invalid_argument("Ambiguous transfer participant");
                }
                it->second = std::addressof(object);
            }
        }

        template<class TDesc>
        const auto& Source(const TDesc* desc) const {
            using Object_t = typename TDesc::Object_t;
            const auto& entry = this->Find(desc);
            if (const auto* pointer = std::any_cast<const Object_t*>(&entry)) {
                return **pointer;
            }
            return *std::any_cast<Object_t*>(entry);
        }

        template<class TDesc>
        auto& Target(const TDesc* desc) const {
            const auto& entry = this->Find(desc);
            const auto* pointer = std::any_cast<typename TDesc::Object_t*>(&entry);
            if (!pointer) {
                throw std::invalid_argument("Transfer target must be writable");
            }
            return **pointer;
        }

    private:
        const std::any& Find(const void* desc) const {
            const auto it = this->objects.find(desc);
            if (it == this->objects.end()) {
                throw std::invalid_argument("Missing transfer participant");
            }
            return it->second;
        }

        std::unordered_map<const void*, std::any> objects;
    };
}