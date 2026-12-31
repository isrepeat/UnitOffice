#pragma once
#include <UnitOffice/DataTransfer.Core/Transfer.h>
#include <UnitOffice/Excel.Core/Table.h>

#include <string>

namespace unitoffice::personaleventsbuilder::core::definitions::contracts {
    struct IPersonalSource {
        struct Columns {
            const excel::core::Column& fullName;
            const excel::core::Column& rank;
            const excel::core::Column& taxId;
            const excel::core::Column& positionCode;
            const excel::core::Column& position;
        };

        const datatransfer::core::TransferEntityDesc<excel::core::Table<std::wstring>>& table;
        Columns columns;

        constexpr const auto& Root() const {
            return this->table;
        }
    };
}