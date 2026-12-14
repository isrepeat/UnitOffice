#pragma once
#include "Table.h"

#include <cstdint>
#include <utility>
#include <map>

namespace unitoffice::excel::core {
    class TableSnapshotSet {
    public:
        using Tables_t = std::map<std::wstring, Table<std::wstring>>;

        TableSnapshotSet(std::uint64_t generation, Tables_t tables)
            : generation{ generation }
            , tables{ std::move(tables) } {
        }

        //
        // Api
        //
        const Table<std::wstring>& GetTable(const std::wstring& id) const & {
            return this->tables.at(id);
        }

        std::uint64_t GetGeneration() const noexcept {
            return this->generation;
        }

    private:
        std::uint64_t generation{};
        Tables_t tables;
    };
}