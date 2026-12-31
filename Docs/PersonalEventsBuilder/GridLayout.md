# Сквозная сетка в PersonalEventsBuilder

Для знакомства с декларативным API начните с [пошагового руководства по композиции](GridComposition.md). В нём показано, как собрать из прямоугольников вложенные блоки, форму с документами и таблицу с динамическими строками и колонками.

Сквозная сетка позволяет нескольким представлениям показывать одни и те же логические колонки или строки. Например, форма может показывать колонки 1–15, а более узкая таблица под ней — 1–13. После прокрутки вправо видимые диапазоны станут 2–16 и 2–14.

## Логическая геометрия в Core

[GridCompositor](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/GridCompositor.h) вычисляет границы в делениях сетки. Операции доступны при компиляции и во время выполнения. Для размещения нужны только координаты и размеры. `GridLayout` проверяет уникальность ключей и обрабатывает коллизии. Ключи формирует вызывающий код.

`GridArea::HorizontalRange()` и `VerticalRange()` возвращают диапазоны `GridRange{ offset, size }`. Начало входит в диапазон, конец исключён. Координаты могут быть отрицательными. Для размещения требуются положительные размеры и представимые типом `int` границы. При накоплении объединения `GridArea{}` обозначает пустую область.

```cpp
constexpr framework::grid::geometry::GridArea code{ 6, 0, 1, 3 };
constexpr auto title = framework::grid::GridCompositor::st_Right(code, { 4, 3 });
constexpr auto horizontal = framework::grid::GridCompositor::st_Span(code.HorizontalRange(), title.HorizontalRange());
constexpr auto area = framework::grid::GridCompositor::st_FromRanges(horizontal, { 4, 2 });
static_assert(area == framework::grid::geometry::GridArea{ 6, 4, 5, 2 });
```

`st_Span` берёт начало первого диапазона и конец последнего, включая промежуток. Обе границы последнего диапазона должны идти не раньше соответствующих границ первого. Для объединения прямоугольников в произвольном порядке служит `st_Union`. Соседние области с общей границей не пересекаются.

## Размещение регионов

`GridLayout::Add` принимает одну запись или набор записей и возвращает их общие границы. Без параметров размещения координаты сохраняются. В `GridPlacement` передаётся прямоугольник якоря. Его можно получить через `layout.Bounds(key)` или взять из результата предыдущего вызова `Add`.

При относительном размещении все записи получают одинаковое смещение. Проверяются отдельные прямоугольники, поэтому промежутки остаются свободными. При конфликте `Reject` отклоняет весь набор, а `FindFree` ищет свободное место по заданному направлению. Записи без ключей тоже участвуют в проверке пересечений.

`GroupKey` объединяет идентификатор группы и номер экземпляра. `RegionKey` добавляет идентификатор региона. Все поля одного документа принадлежат одному `GroupInstance_t`. После удаления документа его номер не используется повторно в этой раскладке.

## Размеры элементов в Core

[GridElement](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Framework/Grid/Elements/GridElement.h) создаёт привязку `GridBinding<T>` для одного размещения. Она хранит адрес элемента. На каждой оси укажите либо положительный размер, либо диапазон с началом и размером. Методы возвращают новую привязку, поэтому один элемент можно использовать в разных композициях с разными размерами.

```cpp
struct Rectangle : framework::grid::elements::GridElement<Rectangle> {};

static constexpr Rectangle a{}, b{}, c{}, d{};
static constexpr auto primary = framework::grid::GridCompositor::st_HorizontalStack(
    a.Size(3, 2),
    b.Size(5, 3),
    c.Size(4, 3)
);
static constexpr auto secondary = framework::grid::GridCompositor::st_HorizontalStack(
    d.Height(2).AlignHorizontallyTo(primary.GetHorizontalRange(b))
);
static constexpr auto composition = framework::grid::GridCompositor::st_Compose(
    framework::grid::GridCompositor::st_Primary(0, primary),
    framework::grid::GridCompositor::st_Below(1, secondary, primary.GetArea(b))
);
```

Внутри второй группы область D равна `{ 3, 0, 5, 2 }`. При размещении под B она переходит в `{ 3, 3, 5, 2 }`. Для вертикального диапазона есть симметричная запись `d.Width(2).AlignVerticallyTo(primary.GetVerticalRange(b))`.

## Параметры отображения региона

`GridElement::GetPresentation()` вызывает необязательный метод экземпляра `crtp_DefaultPresentation() const`. При его отсутствии используются стандартные значения `GridPresentationParams{}`. У полей и таблиц фоновая сетка по умолчанию скрыта, у кнопок видна.

```cpp
static constexpr auto primary = Grid_t::st_HorizontalStack(
    rank.Size(3, 3),
    name.Size(5, 3).Presentation({
        .showBackgroundGridLines = false,
        .isEnabled = false,
    })
);
```

`.Presentation(...)` заменяет весь набор параметров для одного размещения. Пропущенные члены получают значения из `GridPresentationParams{}`. Для динамического элемента можно вызвать `candidates.Presentation(...)` без указания размеров. `VisitPlacements` передаёт декларацию и параметры размещения, а `VisitElements` передаёт только декларацию.

Во время выполнения измените `formLayout.GetPresentation(nameKey).isEnabled` и вызовите `formLayout.Arrange()`. Группа и регион должны быть включены одновременно. Отключение группы сохраняет индивидуальные настройки, а при пересоздании группы они снова берутся из композиции.

## Композиция формы и таблицы

`EventBuilder` выбирает режим и переносит значения полей. `Workspace` владеет двумя экземплярами `GroupLayout` и использует композиции формы и таблицы кандидатов. Модули `Layout` и `Content` работают независимо от `Workspace`.

`GroupLayout::st_Create` принимает композицию `GridGroupComposition` и список групп режима. Декларации должны жить всё время существования `GroupLayout`. `GroupInstance_t` задаёт типы ключа и записи для универсального `GridGroupInstance<TGroupKey, TEntry>`. Каждый экземпляр хранит локальные регионы и их содержимое. `AppendGroup`, `RemoveGroup`, `SetVisible` и `SetEnabled` изменяют состояние групп. Основную группу нельзя удалить. Её скрытие скрывает всю раскладку.

При создании группы `GroupLayout` вызывает у каждого элемента `CreateContent(context)`. Декларация задаёт `regionId` и параметры отображения `presentation`. [RegionCreationContext](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Layout/RegionCreationContext.h) содержит ключ группы, её положение и доступ к границам регионов исходной раскладки. Ссылки на контекст нельзя сохранять после создания региона.

[RegionContent](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Content/RegionContent.h) предоставляет доступ через `Get<T>()`. При копировании раскладки поле остаётся общим с исходной группой, а таблица сохраняет собственный снимок. Для поля и кнопки `Measure()` возвращает `std::nullopt`, их размеры задаёт композиция. Для `GridSizing::Dynamic` компилятор проверяет, что содержимое предоставляет `Bounds() const` с результатом `GridArea`. При размещении регион с нулевой шириной или высотой пропускается.

После изменений вызовите `Arrange()`. Он заново размещает видимые группы в `GridLayout_t`, сохраняя экземпляры полей. Таблица занимает один регион в своей группе. `TableLayoutDesc` описывает колонки без данных. При фиксированных колонках `TableContent::SetData` собирает отдельную таблицу в порядке декларации. Колонки с `source.name` или `source.index` читаются из выборки, остальные получают пустые ячейки. Динамические колонки создаются заново по метаданным результата. При следующем `Arrange()` новая высота учитывается при размещении соседних групп.

[FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) использует `GridCompositor::st_HorizontalStack` для строк полей. Метод `st_VerticalStack` размещает элементы сверху вниз. Оба принимают привязки, вложенные стеки, сетки и повторения. Оба возвращают `GridStack`. Стек и двумерная сетка `GridMatrix` реализуют контракт `concepts::IsGridComposition`. `VisitElements` перечисляет элементы, `Create` создаёт снимок `GridGeometry`, а `Arrange` рассчитывает его с учётом входных данных и измерения динамического содержимого. Стек находит область по адресу декларации через `GetArea`. Методы `GetHorizontalRange` и `GetVerticalRange` возвращают диапазон одного элемента. Для двух элементов используйте `GetHorizontalSpan` или `GetVerticalSpan`. Декларации должны жить дольше композиции. Повтор одной декларации внутри последовательности и поиск отсутствующего элемента приводят к ошибке.

`GridCompositor::st_Compose` объединяет группы с ключами одного типа. Первой идёт единственная группа `st_Primary`. Методы `st_Left`, `st_Right`, `st_Above` и `st_Below` принимают привязку, динамический элемент, строку или колонку. Каждая группа сохраняет свой тип содержимого и размещается целиком. Якорем может служить область поля основной строки, например `primary.GetArea(definitions::Event::Fields::documentType)`. Без якоря боковые группы продолжают ряд, верхние и нижние привязываются к границам основной группы.

`EventModeCatalog` добавляет основную группу и кнопку документа в начало `formGroups` каждого режима. Остальные группы следуют в порядке режима. В `candidatesTableGroups` по умолчанию входит группа `Candidates`. При повторном вхождении ключа `GroupLayout` создаёт новый экземпляр и ищет свободное место в направлении размещения. Так начальные строки документов и строки, добавленные кнопкой, получают одинаковую геометрию и независимые значения.

При создании раскладки кандидатов `Workspace` передаёт в `GroupLayout::st_Create` третьим аргументом `formLayout.GetLayoutData()`. Раскладка сохраняет снимок границ регионов по ключам. При создании группы она подставляет диапазоны из снимка и пропускает отсутствующие [необязательные колонки](GridComposition.md#привязка-к-полям-выбранного-режима). Повторный `Arrange()` использует те же привязки. Смена режима создаёт новую раскладку с актуальными границами.

[CandidatesTableComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/CandidatesTableComposition.p.h) закрепляет каждую колонку за диапазоном поля. Сейчас должность расположена под названием, а под кодом находится самостоятельная колонка `positionCode`. Чтобы занять оба поля, уберите декларацию `positionCode` из `st_Columns` и замените привязку должности следующим вариантом.

```cpp
static constexpr auto columns = framework::grid::GridCompositor::st_Columns(
    definitions::Composition::Candidates_t::Columns::position.AlignHorizontallyTo(
        FormComposition::primary.GetHorizontalSpan(
            definitions::Composition::Form_t::Fields::positionCode,
            definitions::Composition::Form_t::Fields::positionTitle
        )
    )
);
```

Первый свободный элемент начинается с нуля, каждый следующий свободный элемент размещается сразу после предыдущего. Привязки могут оставлять промежутки. Нарушение порядка или пересечение вызывает ошибку при вычислении `constexpr`.

## Вложенные композиции и повторения

Стек вычисляет границы дочерних блоков и переносит каждый блок целиком. По поперечной оси сохраняется положение, заданное привязками. Вложенная композиция хранится по значению, исходные элементы должны жить дольше всех обращений к их геометрии.

```cpp
using Grid_t = framework::grid::GridCompositor;
static constexpr framework::grid::composition::items::GridItemsSource items{ 0 };
static constexpr auto block = Grid_t::st_VerticalStack(
    a.Size(3, 1),
    Grid_t::st_Items(items, Grid_t::st_HorizontalStack(b.Size(1, 2), c.Size(2, 2)))
);
const auto geometry = block.Create(items.Count(3));
```

`GridItemsSource` обозначает источник элементов, `GridItemsData` передаёт количество или ключи при расчёте. `GridItems` хранит шаблон элемента и его переопределения. Для фиксированного количества используйте `st_Items(3, item)`. Вызов `Create` возвращает отдельный снимок. Порядок дочерних блоков в `children` совпадает с порядком размещения. Для повторённого элемента выбирайте конкретный блок перед вызовом `GetArea`. Прямой поиск по всей композиции отклоняет неоднозначные совпадения. В PEB ключ региона уникален внутри группы. Для нескольких редактируемых экземпляров одной группы используйте `AppendGroup`.

## Двумерная сетка

`st_Grid` принимает две оси и необязательные ячейки `st_Cell(column, row, content)`. Колонке задают ширину или горизонтальный диапазон, строке — высоту или вертикальный диапазон. Простой элемент занимает всю ячейку. Вложенный блок располагается от её начала и должен помещаться в её границах.

```cpp
using Data_t = table::TableData;
static constexpr table::TableColumnLayoutDesc column{};
static constexpr table::TableRowLayoutDesc header{}, row{};
static constexpr auto grid = Grid_t::st_Grid(
    Grid_t::st_Columns(
        Grid_t::st_Items(Data_t::columns, column.Width(2))
            .ForKey(L"fullName", column.Width(4))
    ),
    Grid_t::st_Rows(
        header.Height(5),
        Grid_t::st_Items(Data_t::rows, row.Height(6)).At(0, row.Height(8))
    )
);
```

Вне таблицы передайте источники в `grid.Create(Data_t::columns.Keys(names), Data_t::rows.Count(count))`. Массив `names` содержит представления строк `std::wstring_view`. Каждому источнику нужен уникальный идентификатор. `At` отсчитывает позиции от нуля внутри повторения. При нескольких совпадениях действует последнее правило.

`TableLayoutDesc` связывает сетку с данными Excel. `TableContent::SetData` передаёт имена колонок и число строк, затем заменяет снимок после проверки размеров. Заголовок занимает первую строку. `GridGeometry::GetArea(columnIndex, rowIndex)` находит пересечение по двум индексам без выделения памяти под все ячейки. Внешняя раскладка пропускает таблицу без колонок. В WinRT заголовок передаётся отдельно через `HeaderHeight`.

## Контракт раскладки

[Архитектура формы и контракт IFieldContent](FormFields.md) описывают хранение и изменение значений. Сетка отвечает за геометрию и время жизни визуальных элементов.

1. `eventBuilder.GetWorkspace().GetLayoutData()` возвращает раскладки `formLayout` и `candidatesTableLayout` выбранного режима. Обе используют общий тип `GridLayout_t` с границами сетки `GridBounds`, границами содержимого `ContentBounds` и упорядоченными регионами. `Bounds` региона задаёт положение и размер в единицах сетки. `Presentation` задаёт параметры отображения.
2. [IGridLayoutData](../../Sources/Windows/PersonalEventsBuilder.WinRt/IDLs/IGridLayoutData.idl) предоставляет коллекцию `Regions` и необязательный ключ через `GetRegionKey(index)`. [GridLayoutDataEx](../../Sources/Windows/PersonalEventsBuilder/Interop/Ex/GridLayoutDataEx.cs) переносит `IGridRegion.Content` в `GridRegion.Data` библиотеки UDK. У формы и таблицы кандидатов отдельные постоянные `LayoutIdentity`. После `SelectMode()` заново получите рабочую область и `WorkspaceLayoutData`. Структура содержит ссылки на текущие раскладки.
3. Представление задаёт `RegionTemplate` или `RegionTemplateSelector`. [TypeTemplateSelector](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Controls/TypeTemplateSelector.cs) выбирает первый подходящий тип. В [WorkspaceGrid.xaml](../../Sources/Windows/PersonalEventsBuilder/Views/WorkspaceGrid.xaml) обе зоны используют шаблоны для поля `IFieldContent`, кнопки `IButtonContent` и таблицы `ITableContent`. Для каждого региона должен найтись шаблон.
4. [GridCanvas](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/Controls/GridCanvas.xaml.cs) размещает контролы. Для него `Data` — объект контекста шаблона. Сетка не читает значение поля и не выполняет подстановку кандидата.

Таблица занимает один регион. `ITableContent.Data` предоставляет данные, а `ITableGeometry.Columns` и `Rows` передают диапазоны `GridRange` со смещением и размером. Колонки задаются в координатах сетки, начало региона совпадает с началом первой колонки. Строки отсчитываются от верха таблицы с учётом `HeaderHeight`. При отрисовке WinUI вычитает начало первой колонки и высоту шапки для соответствующих панелей. Навигация использует координаты ячейки относительно всего региона.

### Когда переиспользуется контрол

| Уровень | Как определяется идентичность |
| --- | --- |
| Слой | Каждый `GridCanvas` ведёт собственный кэш по `LayoutIdentity`. Форма и таблица одного режима используют разные поверхности. |
| Регион | Внутри слоя `RegionKey` объединяет `GroupId`, `Id` региона и `Occurrence` группы. Непустые ключи должны быть уникальны в пределах снимка. |
| Контрол | [GridLayer](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/Controls/GridLayer.cs) сохраняет элемент при совпадении ключа и экземпляра `DataTemplate`. [RealizedRegion](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/Controls/RealizedRegion.cs) обновляет `DataContext`, если объект данных сменился. |

Передавайте новый снимок при изменении состава, порядка или границ регионов. Для обновления существующего слоя сохраните `LayoutIdentity`. Регион без ключа при обработке нового снимка создаётся заново. Изменение значения через `IFieldContent` не требует нового снимка.

Например, после нажатия «+» форма получает ещё три региона с новым `Occurrence` группы `FormExDocument`. У существующих полей сохраняются ключи и шаблоны. При смене режима прежний слой скрывается. У формы и таблицы `GridLayoutDataCache="12"`. При превышении лимита удаляется слой, который дольше всего не показывали. Данные черновика при этом сохраняются в Core.

## Логический фокус формы и таблицы

В режиме навигации клавиатурный фокус WinUI остаётся на `WorkspaceHost`. [Navigator](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/Navigation/Navigator.cs) хранит текущую поверхность и цель. Переход стрелкой или щелчок активирует цель и обновляет позицию рамки через `CurrentFocusElementChanged`. Свойство `FocusElement` задаёт элемент для измерения границ и прокрутки. При смене ячейки системный фокус передавать ему не требуется.

[WorkspaceNavigation](../../Sources/Windows/PersonalEventsBuilder/Pages/WorkspacePageParts/WorkspaceNavigation.cs) направляет клавиши и символы текущей поверхности через `Navigator`. При вводе в [поле формы](FormFields.md) системный фокус получает редактор, и стрелки перемещают каретку. В таблице активная ячейка определяет подсветку строки и индекс для команды принятия кандидата. Шапка отрисовывается отдельно и не содержит навигационных целей.

`Tab` переключает область между сеткой и панелью команд. При возврате `FocusArea()` проверяет доступность последней цели среди текущих представлений. Если цель исчезла, выбирается первая доступная. Кнопки команд используют системный фокус WinUI.

## Оси и композиция

На [рабочей странице](../../Sources/Windows/PersonalEventsBuilder/Pages/WorkspacePage.xaml) обе секции получают `Composition="{x:Bind EventGrids}"`. [WorkspacePage](../../Sources/Windows/PersonalEventsBuilder/Pages/WorkspacePage.xaml.cs) создаёт `GridComposition` с общей осью колонок и начальным шагом 90. У формы `CompositionOrder="0"` и шаг строк 28, у таблицы — 1 и 24 соответственно.

`GridAxesDesc` объединяет `ColumnAxis` и `RowAxis`. Обычная `GridAxis` задаёт шаг `Step` в логических пикселях WinUI. Ссылка на один экземпляр синхронизирует шаг. Для общей экранной координаты начала используется `SharedGridAxis`. Размер содержимого приходит из раскладки.

Ниже показаны фрагменты настройки осей. Данные и шаблоны для краткости опущены. Используются пространства имён `xmlns:grid="using:UDK.WinUI.Grid"`, `xmlns:controls="using:UDK.WinUI.Grid.Controls"` и `xmlns:views="using:PersonalEventsBuilder.Views"`. Общие ресурсы размещаются в `WorkspaceHost.Resources`.

## 1. Одна независимая сетка

Обе оси можно создать прямо там, где размещён контрол. Для двух независимых сеток такое описание размещается в каждой из них.

```xml
<controls:GridCanvas>
    <controls:GridCanvas.GridAxesDesc>
        <grid:GridAxesDesc>
            <grid:GridAxesDesc.ColumnAxis>
                <grid:GridAxis Step="116" />
            </grid:GridAxesDesc.ColumnAxis>
            <grid:GridAxesDesc.RowAxis>
                <grid:GridAxis Step="40" />
            </grid:GridAxesDesc.RowAxis>
        </grid:GridAxesDesc>
    </controls:GridCanvas.GridAxesDesc>
</controls:GridCanvas>
```

При ширине содержимого 24 и высоте 6 получится 24 колонки шириной 116 и 6 строк высотой 40. Уменьшение зоны сокращает количество видимых ячеек. Шаг и логический размер сетки сохраняются.

## 2. Общие колонки для представлений друг под другом

У формы и таблицы могут различаться количество строк, высота строки и ширина поверхности. Для согласования колонок объявите одну ось и передайте её обеим раскладкам.

```xml
<grid:SharedGridAxis x:Key="EventColumns"
                   Step="116" />

<grid:GridAxesDesc x:Key="FormGrid"
                     ColumnAxis="{StaticResource EventColumns}">
    <grid:GridAxesDesc.RowAxis>
        <grid:GridAxis Step="40" />
    </grid:GridAxesDesc.RowAxis>
</grid:GridAxesDesc>

<grid:GridAxesDesc x:Key="CandidatesGrid"
                     ColumnAxis="{StaticResource EventColumns}">
    <grid:GridAxesDesc.RowAxis>
        <grid:GridAxis Step="28" />
    </grid:GridAxesDesc.RowAxis>
</grid:GridAxesDesc>
```

В соответствующих зонах разместите представления.

```xml
<views:WorkspaceGrid GridAxesDesc="{StaticResource FormGrid}" />
```

```xml
<views:WorkspaceGrid GridAxesDesc="{StaticResource CandidatesGrid}" />
```

Горизонтальная прокрутка сдвигает обе сетки. Изменение высоты строки или вертикальная прокрутка внутри таблицы затрагивает только таблицу. Между связанными зонами может находиться сводка или другое представление.

## 3. Общие строки для представлений рядом

Пусть слева показаны имена, а справа — сведения по тем же записям. Обеим раскладкам нужна одна ось строк. Колонки каждая определяет самостоятельно.

```xml
<grid:SharedGridAxis x:Key="CandidateRows"
                   Step="28" />

<grid:GridAxesDesc x:Key="NamesGrid"
                     RowAxis="{StaticResource CandidateRows}">
    <grid:GridAxesDesc.ColumnAxis>
        <grid:GridAxis Step="180" />
    </grid:GridAxesDesc.ColumnAxis>
</grid:GridAxesDesc>

<grid:GridAxesDesc x:Key="DetailsGrid"
                     RowAxis="{StaticResource CandidateRows}">
    <grid:GridAxesDesc.ColumnAxis>
        <grid:GridAxis Step="90" />
    </grid:GridAxesDesc.ColumnAxis>
</grid:GridAxesDesc>
```

Каждому `GridCanvas` передайте свою раскладку через `GridAxesDesc="{StaticResource NamesGrid}"` или `GridAxesDesc="{StaticResource DetailsGrid}"`. Для визуального совпадения горизонтальных линий выровняйте верхние края поверхностей с учётом высоты заголовков.

## 4. Два представления одной координатной области

Чтобы синхронизировать обе оси, передайте один ресурс `GridAxesDesc` целиком. Например, с ресурсом `FormGrid` из второго примера замените и ось строк на `SharedGridAxis`.

```xml
<views:WorkspaceGrid GridAxesDesc="{StaticResource FormGrid}" />
```

```xml
<views:WorkspaceGrid GridAxesDesc="{StaticResource FormGrid}" />
```

Оба представления получают одинаковые шаги и общее начало координат. В каждой зоне по-прежнему рисуется только помещающаяся часть сетки.

## 5. Шапка, имена строк и основная таблица

Для трёх связанных поверхностей можно переиспользовать оси `EventColumns` и `CandidateRows` из примеров выше.

```xml
<grid:GridAxesDesc x:Key="HeaderGrid"
                     ColumnAxis="{StaticResource EventColumns}">
    <grid:GridAxesDesc.RowAxis>
        <grid:GridAxis Step="28" />
    </grid:GridAxesDesc.RowAxis>
</grid:GridAxesDesc>

<grid:GridAxesDesc x:Key="BodyGrid"
                     ColumnAxis="{StaticResource EventColumns}"
                     RowAxis="{StaticResource CandidateRows}" />
```

Разместите шапку с `HeaderGrid` над основной таблицей с `BodyGrid`, а панель имён с `NamesGrid` из третьего примера — слева от неё. Прокрутка основной таблицы по горизонтали сдвинет шапку, по вертикали — панель имён. Ветви дерева зон могут различаться: связь проходит через ресурс оси.

## Как влияют размеры зон и сплиттеры

### Компоновка рабочей страницы

[WorkspaceHost](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Layout/Controls/WorkspaceHost.xaml.cs) размещает секции согласно дереву зон. На рабочей странице `FormZone` и `CandidatesZone` находятся в контейнере `Direction="Rows"` с `SequentialScroll="True"`. Между ними задан `Splitter`. При автоматическом размере `GridCanvas` рассчитывает запрошенный размер по `ContentBounds`, шагу осей и общему началу координат.

Страница явно объявляет вкладки в отдельном `StackPanel`. Порядок вкладок может отличаться от порядка зон.

```xml
<udkLayoutControls:ZoneTab TargetZone="{x:Bind FormZone}" />
<udkLayoutControls:ZoneTab TargetZone="{x:Bind CandidatesZone}" />
```

Префикс `udkLayoutControls` обозначает `using:UDK.WinUI.Layout.Controls`. При `IsAvailable="False"` скрываются зона и вкладка. При `IsExpanded="False"` вкладка остаётся доступной. Для `FormZone` задано `CanCollapse="False"`.

### Влияние на видимые ячейки

В контейнере с последовательной вертикальной прокруткой свойство `Zone.IsExpanded` управляет сворачиванием строки. Между двумя раскрытыми зонами остаётся один из исходных разделителей. Явный `Splitter` имеет преимущество перед обычным промежутком. Среди нескольких сплиттеров выбирается экземпляр с наибольшим `CollapsePriority` (по умолчанию 0), при равенстве — верхний. Например, `<udkLayout:Splitter Style="{StaticResource WideHandle}" CollapsePriority="10" />` сохранит свой шаблон и будет менять размеры ближайших раскрытых соседей. У верхнего и нижнего края контейнера разделители скрываются. При разворачивании исходные разделители возвращаются.

Форма и таблицы используют общий центр основной группы в горизонтальном диапазоне участвующих поверхностей. При увеличении окна по краям появляются дополнительные целые колонки разлиновки с прежним шагом. Предел прокрутки с каждой стороны определяет край занятой области текущего режима. Общая полоса появляется, когда поля выходят за видимый диапазон хотя бы с одной стороны. При изменении ширины сохраняется сдвиг относительно центрированного положения в пределах нового диапазона. Изменение ширины внутренней подзоны при прежних внешних границах меняет только видимый в ней фрагмент.

Движок рисует только целые ячейки. Начало колонок рассчитывается в координатах окна по общему горизонтальному диапазону участвующих поверхностей. Каждая поверхность показывает только полностью попавшие в неё колонки. Одинаковые номера колонок совпадают по экранной координате X даже при разных левых краях зон. Строки начинаются у верхнего края каждой поверхности.

- **Сплиттер справа от таблицы.** Если форма шире и её границы остаются на месте, сужение таблицы скрывает справа целые колонки только у таблицы.
- **Сплиттер слева от таблицы.** Движение левой границы скрывает или открывает колонки таблицы. Если край проходит внутри колонки 2, первой отображается целая колонка 3 под колонкой 3 формы.
- **Две панели рядом с общей осью колонок.** Каждая показывает колонки общей сетки, целиком попавшие в её горизонтальный диапазон. Колонка, пересечённая сплиттером, может отсутствовать в обеих панелях.
- **Зона уже одной колонки или ниже одной строки.** На этой поверхности не помещается целая ячейка, поэтому сетка не рисуется.

Реализация расчёта доступна в [GridAxis.cs](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/GridAxis.cs), а отрисовка и обработка мыши — в [GridCanvas.xaml.cs](../../Sources/Windows/PersonalEventsBuilder/UDK/WinUI/Grid/Controls/GridCanvas.xaml.cs).