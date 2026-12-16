#pragma once
#include <UnitOffice/Reflaction.Core/Schema.h>

#include <string_view>
#include <tuple>

namespace unitoffice::personaleventsbuilder::core {
    namespace refl = unitoffice::reflaction::core;

    // Пустое имя означает основную книгу, путь к которой задан при запуске.
    struct WorkbookSpec {
        std::wstring_view fileName;
    };

    struct DeclensionTableSpec {
        const wchar_t* id;
        WorkbookSpec workbook;
        std::wstring_view query;
        std::wstring_view keyColumn;
    };

    template<class TKey, class TTarget>
    struct DeclensionSpec {
        DeclensionTableSpec table;
        TKey key;
        TTarget target;
    };

    template<class TSchema, class TTransforms = std::tuple<>>
    struct CandidateSourceSpec {
        using Object_t = typename TSchema::Root_t;

        const wchar_t* id;
        WorkbookSpec workbook;
        std::wstring_view query;
        TSchema schema;
        TTransforms transforms{};
    };
}