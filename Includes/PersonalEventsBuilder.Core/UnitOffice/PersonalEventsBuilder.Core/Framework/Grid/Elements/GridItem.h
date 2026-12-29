#pragma once
#include "GridElement.h"

#include <concepts>

namespace unitoffice::personaleventsbuilder::core::framework::grid::elements {
    // Декларация явно разрешает использование в Grid через вложенный тип GridItemTag_crtp_t.
    // Маркер не добавляет полей и не требует наследования от базового класса.
    struct GridItemTag {};

    namespace concepts {
        template<typename TDesc>
        concept IsGridItemDesc = std::same_as<typename TDesc::GridItemTag_crtp_t, GridItemTag>;
    } // namespace concepts

    // При прямом наследовании агрегата от GridElement IntelliSense выдавал E3158 и E0289:
    // он не мог вывести параметр шаблона по именованному инициализатору .value.
    // MSVC при этом успешно компилировал те же декларации в режиме C++20.
    //
    // В выражении `static constexpr Grid_t::Item_t name = FieldDesc{ .value = path };`
    // сначала выводится тип обычного агрегата FieldDesc, затем конструктор GridItem
    // получает уже известный TDesc. CRTP подключается только на втором этапе.
    //
    // Наследование от TDesc сохраняет прямой доступ к членам декларации.
    // GridElement добавляет Size, Width и привязки к диапазонам. В GridBinding
    // хранится адрес самого GridItem, поэтому элемент должен пережить все привязки.
    template<concepts::IsGridItemDesc TDesc>
    struct GridItem : TDesc, GridElement<GridItem<TDesc>> {
        constexpr GridItem(const TDesc& desc)
            : TDesc{ desc } {
        }
    };
}