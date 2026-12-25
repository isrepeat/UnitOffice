#pragma once
#include <UnitOffice/Excel.Core/Table.h>

#include <memory>
#include <string>

namespace unitoffice::personaleventsbuilder::core::data {
    struct CandidateSample {
        static std::shared_ptr<const excel::core::Table<std::wstring>> st_GetData() {
            static const auto sample = std::make_shared<const excel::core::Table<std::wstring>>(
                excel::core::Table<std::wstring>::st_FromRows(
                    { L"rank", L"fullName", L"taxId", L"position" },
                    {
                        { L"Капітан", L"Коваль І. П.", L"TEST-001", L"Командир" },
                        { L"Сержант", L"Гончар О. М.", L"TEST-002", L"Інструктор" },
                        { L"Солдат", L"Бондар А. С.", L"TEST-003", L"Водій" }
                    }
                )
            );
            return sample;
        }
    };
}