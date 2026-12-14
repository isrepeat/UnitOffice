#pragma once
#include "../Enums/OperationResource.h"

#include <functional>
#include <stop_token>
#include <algorithm>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>
#include <map>

namespace unitoffice::personaleventsbuilder::core::operations {
    struct OperationInfo {
        std::uint64_t id{};
        std::wstring titleKey;
        std::wstring detail;
        enums::OperationResource operationResources{};
        bool cancellable{};
        bool cancellationRequested{};
        double progress = -1;
    };

    // Реестр и области живут в потоке владельца. Рабочие потоки получают только stop_token.
    class OperationManager {
        struct Entry {
            OperationInfo operationInfo;
            std::stop_source stopSource;
        };

    public:
        class Scope {
        public:
            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;

            Scope(Scope&& scope) noexcept
                : operationManager{ std::exchange(scope.operationManager, nullptr) }
                , id{ scope.id }
                , stopToken{ std::move(scope.stopToken) } {
            }

            ~Scope() {
                if (this->operationManager) {
                    this->operationManager->operationEntriesById.erase(this->id);
                    this->operationManager->Notify();
                }
            }

            //
            // Api
            //
            std::uint64_t Id() const noexcept {
                return this->id;
            }

            std::stop_token StopToken() const noexcept {
                return this->stopToken;
            }

            void Report(double progress) {
                auto& operationInfo = this->operationManager->operationEntriesById.at(this->id).operationInfo;
                operationInfo.progress = std::clamp(progress, 0.0, 1.0);
                this->operationManager->Notify();
            }

        private:
            friend class OperationManager;

            Scope(OperationManager& operationManager, std::uint64_t id, std::stop_token stopToken) noexcept
                : operationManager{ &operationManager }
                , id{ id }
                , stopToken{ std::move(stopToken) } {
            }

        private:
            OperationManager* operationManager;
            std::uint64_t id;
            std::stop_token stopToken;
        };

        explicit OperationManager(std::function<void()> changedFn)
            : changedFn{ std::move(changedFn) } {
        }

        OperationManager(const OperationManager&) = delete;
        OperationManager& operator=(const OperationManager&) = delete;

        //
        // Api
        //
        Scope BeginOperation(OperationInfo operationInfo) {
            const auto id = ++this->lastId;
            operationInfo.id = id;
            const auto& entry = this->operationEntriesById.emplace(id, Entry{ std::move(operationInfo), {} }).first->second;
            Scope scope{ *this, id, entry.stopSource.get_token() };
            this->Notify();
            return scope;
        }

        std::vector<OperationInfo> GetActiveOperations() const {
            std::vector<OperationInfo> operationInfos;
            for (const auto& [id, entry] : this->operationEntriesById) {
                operationInfos.push_back(entry.operationInfo);
            }
            return operationInfos;
        }

        void CancelOperation(std::uint64_t id, bool releaseResources = false) {
            auto it = this->operationEntriesById.find(id);
            if (it == this->operationEntriesById.end() || !it->second.operationInfo.cancellable) {
                return;
            }
            auto& operationInfo = it->second.operationInfo;
            if (operationInfo.cancellationRequested && !releaseResources) {
                return;
            }
            if (releaseResources) {
                operationInfo.operationResources = enums::OperationResource::None;
            }
            operationInfo.cancellationRequested = true;
            it->second.stopSource.request_stop();
            this->Notify();
        }

    private:
        void Notify() const noexcept {
            try {
                this->changedFn();
            } catch (...) {
                // Ошибка наблюдателя не должна прерывать разрушение области операции.
            }
        }

    private:
        std::function<void()> changedFn;

        std::uint64_t lastId{};
        std::map<std::uint64_t, Entry> operationEntriesById;
    };
}