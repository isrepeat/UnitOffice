#pragma once
#include "Details/Transaction.h"
#include "Details/Bindings.h"
#include "TransferEntityDescBase.h"
#include "TransferDesc.h"

#include <type_traits>
#include <functional>
#include <concepts>
#include <utility>

namespace unitoffice::datatransfer::core {
    namespace concepts {
        template<class TObject>
        concept TransferEntity = requires(const TObject& object) {
            requires std::is_lvalue_reference_v<decltype(object.GetTransferDesc())>;
            requires std::same_as<
                typename std::remove_cvref_t<decltype(object.GetTransferDesc())>::Object_t,
                std::remove_cvref_t<TObject>
            >;
        };
    }

    class Transfer {
    public:
        template<class... TSteps>
        explicit Transfer(const TransferDesc<TSteps...>& transferDesc)
            : executeFn{ [transferDesc](const details::Bindings& bindings) {
                Transfer::st_Run(transferDesc, bindings);
            } } {
        }

        //
        // Api
        //
        template<class TDesc, class TObject>
        Transfer& Bind(const TDesc& desc, TObject& object) {
            this->bindings.Bind(desc, object, true);
            return *this;
        }

        template<class TDesc, class TObject>
        Transfer& Bind(const TDesc&&, TObject&) = delete;

        void Execute() const {
            this->executeFn(this->bindings);
        }

        template<class... TSteps, concepts::TransferEntity... TObjects>
        static void st_Execute(const TransferDesc<TSteps...>& transferDesc, TObjects&... objects) {
            details::Bindings bindings;
            (bindings.Bind(std::as_const(objects).GetTransferDesc(), objects, false), ...);
            Transfer::st_Run(transferDesc, bindings);
        }

    private:
        template<class... TSteps>
        static void st_Run(const TransferDesc<TSteps...>& transferDesc, const details::Bindings& bindings) {
            // Проверяем участников всего контракта до первого чтения данных.
            auto validateFn = [&bindings](const auto& rule) {
                bindings.Source(rule.source.desc);
                bindings.Target(rule.target.desc);
            };
            transferDesc.Visit(validateFn);

            // Все вложенные контракты разделяют один журнал отката.
            details::Transaction transaction;
            auto writeFn = [&](const auto& rule) {
                const auto& source = bindings.Source(rule.source.desc);
                auto& target = bindings.Target(rule.target.desc);
                const auto& value = rule.source.Read(source);
                transaction.Write(rule.target.path.Get(target), value);
            };
            transferDesc.Visit(writeFn);
            transaction.Commit();
        }

    private:
        details::Bindings bindings;
        std::function<void(const details::Bindings&)> executeFn;
    };
}