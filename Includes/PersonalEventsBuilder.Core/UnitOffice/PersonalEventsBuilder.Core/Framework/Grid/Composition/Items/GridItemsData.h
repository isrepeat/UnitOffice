#pragma once
#include <string_view>
#include <stdexcept>
#include <cstddef>
#include <span>

namespace unitoffice::personaleventsbuilder::core::framework::grid::composition::items {
    // Ключи используются только во время расчёта.
    struct GridItemsData {
        std::size_t source;
        std::size_t count;
        std::span<const std::wstring_view> keys{};

        static constexpr GridItemsData Find(std::span<const GridItemsData> inputs, std::size_t source) {
            const GridItemsData* result = nullptr;
            for (const auto& input : inputs) {
                if (input.source == source) {
                    if (result || (!input.keys.empty() && input.keys.size() != input.count)) {
                        throw std::invalid_argument("Ambiguous grid input");
                    }
                    result = &input;
                }
            }
            if (!result) {
                throw std::invalid_argument("Missing grid input");
            }
            return *result;
        }
    };
}