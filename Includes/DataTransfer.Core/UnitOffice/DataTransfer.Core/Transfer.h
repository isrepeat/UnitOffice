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
        using TransferData_t = typename std::remove_cvref_t<decltype(std::declval<const TObject&>().GetTransferDesc())>::Object_t;

        template<class TObject>
        concept WrappedEntity = requires(TObject& object, const TObject& reader) {
            { reader.GetData() } -> std::same_as<const TransferData_t<TObject>&>;
            { object.GetData() } -> std::same_as<std::conditional_t<std::is_const_v<TObject>, const TransferData_t<TObject>&, TransferData_t<TObject>&>>;
        };

        template<class TObject>
        concept TransferEntity = requires(const TObject& object) {
            requires std::is_lvalue_reference_v<decltype(object.GetTransferDesc())>;
            requires std::same_as<TransferData_t<TObject>, std::remove_cvref_t<TObject>> || WrappedEntity<TObject>;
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
            (Transfer::st_Bind(bindings, objects), ...);
            Transfer::st_Run(transferDesc, bindings);
        }

    private:
        template<concepts::TransferEntity TObject>
        static void st_Bind(details::Bindings& bindings, TObject& object) {
            const auto& desc = std::as_const(object).GetTransferDesc();
            if constexpr (std::same_as<concepts::TransferData_t<TObject>, std::remove_cvref_t<TObject>>) {
                bindings.Bind(desc, object, false);
            } else {
                if constexpr (requires { { std::as_const(object).IsReadOnly() } -> std::same_as<bool>; }) {
                    if (std::as_const(object).IsReadOnly()) {
                        bindings.Bind(desc, std::as_const(object).GetData(), false);
                        return;
                    }
                }
                bindings.Bind(desc, object.GetData(), false);
            }
        }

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
                transaction.Track(target);
                rule.Execute(source, target);
            };
            transferDesc.Visit(writeFn);
            transaction.Commit();
        }

    private:
        details::Bindings bindings;
        std::function<void(const details::Bindings&)> executeFn;
    };
}