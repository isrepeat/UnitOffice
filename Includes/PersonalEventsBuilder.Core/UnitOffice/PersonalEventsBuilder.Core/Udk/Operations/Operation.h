#pragma once
#include "OperationManager.h"

#include <functional>
#include <stop_token>

namespace unitoffice::personaleventsbuilder::core::udk::operations {
    template<class TResult>
    struct Operation {
        OperationManager::Scope operationScope;
        std::function<TResult(std::stop_token)> execute;
        std::function<void(TResult)> apply;
    };
}