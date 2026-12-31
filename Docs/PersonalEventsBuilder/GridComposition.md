# Геометрия сетки от прямоугольника до формы и таблицы

Начнём с четырёх прямоугольников. Затем привяжем один к другому, соберём список и двумерную сетку. В конце используем те же операции для документов формы и таблицы кандидатов.

| Задача | Что использовать |
|---|---|
| Поставить блоки друг за другом | [Горизонтальный и вертикальный стеки](#stacks) |
| Совместить границы элементов | [Диапазоны и привязки](#ranges) |
| Повторить элемент или целый блок | [Шаблоны и источники](#items) |
| Задать общие оси и наполнить ячейки | [Двумерная сетка](#matrix) |
| Менять состав формы во время работы | [Группы формы](#groups) |
| Рассчитать строки и колонки по данным | [Таблицы](#tables) |

Фрагменты C++ идут по порядку и используют имена из предыдущих примеров. Контекст — пространство имён `unitoffice::personaleventsbuilder::core::presentation::workspace::composition` из [CandidatesTableComposition.p.h](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/CandidatesTableComposition.p.h). Схемы показывают взаимное расположение. Точные размеры заданы в делениях сетки.

## 1. Элемент и его размещение

```cpp
using Grid_t = framework::grid::GridCompositor;
using Area_t = framework::grid::geometry::GridArea;

struct Rectangle : framework::grid::elements::GridElement<Rectangle> {};

static constexpr Rectangle a{}, b{}, c{}, d{};
static constexpr auto small = a.Size(3, 2);
static constexpr auto large = a.Width(5).Height(4);
```

`a` задаёт идентичность элемента. `small` и `large` описывают два варианта его размещения. Каждый вызов возвращает новую привязку `GridBinding` и сохраняет исходную декларацию без изменений. Привязка хранит адрес элемента, поэтому декларация должна жить дольше композиции.

Для прямоугольника нужны обе оси. На каждой оси задают либо положительный размер, либо готовый диапазон с началом и размером. Повторно задать одну ось нельзя. Для колонки достаточно горизонтальной оси, для строки — вертикальной.

<a id="stacks"></a>

## 2. Два направления стека

```cpp
static constexpr auto across = Grid_t::st_HorizontalStack(
    small,
    b.Size(5, 3),
    c.Size(4, 2)
);

static constexpr auto down = Grid_t::st_VerticalStack(
    small,
    b.Size(5, 3),
    c.Size(4, 2)
);
```

```text
across · 12 × 3             down · 5 × 7
┌─────┬─────────┬───────┐   ┌─────┐
│  A  │    B    │   C   │   │  A  │
└─────┤         ├───────┘   ├─────┴───┐
      └─────────┘           │    B    │
                            ├───────┬─┘
                            │   C   │
                            └───────┘
```

Оба вызова создают `GridStack`. В горизонтальном стеке следующий элемент начинается за правой границей предыдущего, в вертикальном — за нижней. При размерах из примера по основной оси берётся сумма, по поперечной — максимум. Короткие элементы сохраняют свои размеры.

```cpp
static_assert(across.GetArea(b) == Area_t{ 3, 0, 5, 3 });
static_assert(down.GetArea(b) == Area_t{ 0, 2, 5, 3 });
```

Порядок полей `GridArea` — X, Y, ширина, высота. Начало координат находится слева сверху, Y растёт вниз.

### Вложенные стеки

Нужно две строки одинаковой ширины, но с разными местами разделения. Соберём каждую строку отдельно.

```cpp
static constexpr auto pairOfRows = Grid_t::st_VerticalStack(
    Grid_t::st_HorizontalStack(
        a.Size(3, 2),
        b.Size(5, 2)
    ),
    Grid_t::st_HorizontalStack(
        c.Size(5, 3),
        d.Size(3, 3)
    )
);
```

```text
┌─────┬─────────┐
│  A  │    B    │
├─────┴───┬─────┤
│    C    │  D  │
└─────────┴─────┘
```

Внешний стек видит два блока размером 8 × 2 и 8 × 3. Граница между A и B никак не ограничивает положение D.

<a id="ranges"></a>

## 3. Как поставить D под B

Возьмём верхнюю строку с одинаковой высотой элементов. Это важно, потому что вертикальный стек ставит второй блок под всей первой строкой.

```cpp
static constexpr auto primary = Grid_t::st_HorizontalStack(
    a.Size(3, 2),
    b.Size(5, 2),
    c.Size(4, 2)
);

static constexpr auto secondary = Grid_t::st_HorizontalStack(
    d.Height(2).AlignHorizontallyTo(primary.GetHorizontalRange(b))
);

static constexpr auto aligned = Grid_t::st_VerticalStack(primary, secondary);
static_assert(aligned.GetArea(d) == Area_t{ 3, 2, 5, 2 });
```

```text
┌─────┬─────────┬───────┐
│  A  │    B    │   C   │
└─────┼─────────┼───────┘
      │    D    │
      └─────────┘
```

Читайте выражение изнутри. `GetHorizontalRange(b)` берёт у B начало X = 3 и ширину 5. `AlignHorizontallyTo` передаёт D обе величины. Высоту D задаёт `Height(2)`. Положение по Y определяет внешний стек.

### Как растянуть D от начала B до конца C

```cpp
static constexpr auto wide = Grid_t::st_VerticalStack(
    primary,
    Grid_t::st_HorizontalStack(
        d.Height(2).AlignHorizontallyTo(primary.GetHorizontalSpan(b, c))
    )
);
static_assert(wide.GetArea(d) == Area_t{ 3, 2, 9, 2 });
```

```text
┌─────┬─────────┬───────┐
│  A  │    B    │   C   │
└─────┼─────────┴───────┤
      │        D        │
      └─────────────────┘
```

`GetHorizontalSpan(b, c)` охватывает диапазон [3, 12), включая возможный промежуток между элементами. Если увеличить ширину B, правая граница D сместится вместе с C.

| Что взять | По горизонтали | По вертикали |
|---|---|---|
| Диапазон элемента | `primary.GetHorizontalRange(b)` | `down.GetVerticalRange(b)` |
| От начала первого до конца последнего | `primary.GetHorizontalSpan(b, c)` | `down.GetVerticalSpan(b, c)` |
| Применить к D | `d.Height(2).AlignHorizontallyTo(range)` | `d.Width(2).AlignVerticallyTo(range)` |

Для поиска нужен тот же объект, который участвовал в композиции. Если в результате несколько экземпляров B, сначала выберите конкретный блок в снимке геометрии.

<a id="items"></a>

## 4. Повторение элемента и целой строки

### Известное количество

```cpp
static constexpr auto uniform = Grid_t::st_HorizontalStack(
    Grid_t::st_Items(4, a.Size(3, 2))
);

static constexpr auto varied = Grid_t::st_HorizontalStack(
    Grid_t::st_Items(4, a.Size(3, 2))
        .At(1, a.Size(5, 2))
        .At(3, a.Size(2, 2))
);
```

```text
uniform   ┌─────┬─────┬─────┬─────┐
          │  A  │  A  │  A  │  A  │
          └─────┴─────┴─────┴─────┘
varied    ┌─────┬─────────┬─────┬───┐
          │  A  │    A    │  A  │ A │
          └─────┴─────────┴─────┴───┘
индекс       0       1       2    3
```

`st_Items` задаёт количество и общий шаблон. `At` заменяет шаблон по индексу внутри повторения. Во втором случае ширины равны 3, 5, 3 и 2. Направление повторения задаёт окружающий стек.

### Количество приходит с данными

```cpp
using ItemsSource_t = framework::grid::composition::items::GridItemsSource;
static constexpr ItemsSource_t records{ 0 };

static constexpr auto list = Grid_t::st_VerticalStack(
    a.Size(8, 2),
    Grid_t::st_Items(records, b.Size(8, 3))
);

const auto emptyList = list.Create(records.Count(0));
const auto threeRecords = list.Create(records.Count(3));
```

Число 0 в `records{ 0 }` — идентификатор источника. Количество передаётся через `Count`. Из одной декларации получаются два независимых снимка. В первом остаётся только A высотой 2, во втором под ним добавляются три B и общая высота достигает 11.

### Повторяем составной блок

```cpp
static constexpr auto record = Grid_t::st_HorizontalStack(
    b.Size(2, 2),
    c.Size(4, 2),
    d.Size(2, 2)
);

static constexpr auto catalog = Grid_t::st_VerticalStack(
    a.Size(8, 2),
    Grid_t::st_Items(records, record)
);

const auto catalogGeometry = catalog.Create(records.Count(3));
```

```text
┌───────────────┐
│       A       │
├───┬───────┬───┤
│ B │   C   │ D │
├───┼───────┼───┤
│ B │   C   │ D │
├───┼───────┼───┤
│ B │   C   │ D │
└───┴───────┴───┘
```

В `catalogGeometry.children` первым идёт заголовок A, затем три экземпляра строки. Чтобы найти C во второй записи, используйте `catalogGeometry.children[2].GetArea(c)`. Индекс 0 уже занят заголовком.

<a id="matrix"></a>

## 5. Общие колонки и строки

Если границы колонок должны совпадать во всех строках, задайте две оси. `st_Grid` создаёт `GridMatrix`. Направление перечисления аргументов здесь не задаёт порядок размещения блоков. Каждая ячейка определяется пересечением колонки и строки.

```cpp
static constexpr Rectangle left{}, right{}, top{}, bottom{};

static constexpr auto columns = Grid_t::st_Columns(
    left.Width(3),
    right.Width(5)
);
static constexpr auto rows = Grid_t::st_Rows(
    top.Height(2),
    bottom.Height(3)
);

static constexpr auto matrix = Grid_t::st_Grid(columns, rows);
static_assert(matrix.GetArea(right, bottom) == Area_t{ 3, 2, 5, 3 });
```

Теперь заполним ту же сетку. Обычный элемент занимает всю ячейку. Вложенная композиция начинается в её левом верхнем углу и должна помещаться в её границах.

```cpp
static constexpr auto filled = Grid_t::st_Grid(
    columns,
    rows,
    Grid_t::st_Cell(left, top, a),
    Grid_t::st_Cell(right, top, b),
    Grid_t::st_Cell(left, bottom, c),
    Grid_t::st_Cell(right, bottom, d)
);

static constexpr auto split = Grid_t::st_Grid(
    columns,
    rows,
    Grid_t::st_Cell(left, top, a),
    Grid_t::st_Cell(right, top, b),
    Grid_t::st_Cell(
        right,
        bottom,
        Grid_t::st_HorizontalStack(
            c.Size(2, 3),
            d.Size(3, 3)
        )
    )
);
```

```text
matrix              filled              split
┌─────┬─────────┐   ┌─────┬─────────┐   ┌─────┬─────────┐
│     │         │   │  A  │    B    │   │  A  │    B    │
├─────┼─────────┤   ├─────┼─────────┤   ├─────┼───┬─────┤
│     │         │   │  C  │    D    │   │     │ C │  D  │
└─────┴─────────┘   └─────┴─────────┘   └─────┴───┴─────┘
```

Во всех трёх вариантах две колонки и две строки. В `split` нижняя левая ячейка свободна. Разделитель между C и D существует только внутри правой нижней ячейки.

<a id="groups"></a>

## 6. От зависимого прямоугольника к форме

Когда нижний блок нужно скрывать, удалять или добавлять несколько раз, дайте ему собственный ключ группы. Возьмём `primary` и `secondary` из раздела 3.

```cpp
static constexpr auto grouped = Grid_t::st_Compose(
    Grid_t::st_Primary(0, primary),
    Grid_t::st_Below(1, secondary, primary.GetArea(b))
);
```

Группа 0 служит основной. В группе 1 ширина и X прямоугольника D по-прежнему берутся из `GetHorizontalRange(b)`. Якорь `primary.GetArea(b)` в `st_Below` задаёт нижнюю границу B, от которой начинается группа 1. Если сосед A станет выше B, вертикальный стек поставит следующую строку под самым высоким элементом, а якорь позволит сохранить D непосредственно под B.

| Операция | Где появляется группа |
|---|---|
| `st_Primary` | В основе композиции, всегда первой |
| `st_Left` и `st_Right` | Слева и справа от якоря |
| `st_Above` и `st_Below` | Над и под якорем |

Без явного якоря боковые группы продолжают ряд, а верхние и нижние привязываются к границам основной группы. Ключи всех групп должны иметь один тип.

### Дополнительные документы в PEB

В [FormComposition.p.h](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/FormComposition.p.h) основная строка содержит поля сотрудника и документа. Возьмём из неё якорь, а также готовые стеки кнопки и дополнительного документа. Для наглядности оставим только три группы.

```cpp
using Form_t = FormComposition;
using Group_t = enums::GroupId;

static constexpr auto documentAnchor =
    Form_t::primary.GetArea(definitions::Event::Fields::documentType);

static constexpr auto form = Grid_t::st_Compose(
    Form_t::formBounds,
    Grid_t::st_Primary(Group_t::Form, Form_t::primary),
    Grid_t::st_Above(Group_t::FormBtnDocument, Form_t::button, documentAnchor),
    Grid_t::st_Below(Group_t::FormExDocument, Form_t::document, documentAnchor)
);
```

```text
                   ┌─────┐
                   │  +  │
┌──────────────────┼─────┼───────┬──────┐
│ Поля сотрудника  │ Вид │ Номер │ Дата │  Основная группа
└──────────────────┼─────┼───────┼──────┤
                   │ Вид │ Номер │ Дата │  Документ 1
                   ├─────┼───────┼──────┤
                   │ Вид │ Номер │ Дата │  Документ 2
                   └─────┴───────┴──────┘
```

`Form_t::button` содержит один элемент `addDocument.Size(1, 1)`. Стек `Form_t::document` содержит три поля шириной 1 и высотой 3. Общий якорь совмещает кнопку и начало каждой строки с полем вида документа.

В декларации есть только один шаблон дополнительного документа. Два документа на схеме — два экземпляра этой группы со своими значениями. Начальный состав выбирает режим. Во время работы `GroupLayout` добавляет и удаляет экземпляры через `AppendGroup` и `RemoveGroup`, управляет видимостью и доступностью через `SetVisible` и `SetEnabled`. После изменений `Arrange()` пересчитывает расположение с сохранением состояния полей.

<a id="tables"></a>

## 7. От двумерной сетки к таблице

Для внешней раскладки таблица занимает один регион. Внутри региона `GridMatrix` описывает оси. Значения ячеек поступают с данными, поэтому перечислять их через `st_Cell` не требуется.

### Фиксированные колонки и динамические строки

```cpp
using Data_t = table::TableData;
using Columns_t = definitions::Composition::Candidates_t::Columns;

static constexpr table::TableRowLayoutDesc header{}, row{};
static constexpr Grid_t::Item_t column = table::TableColumnLayoutDesc{};

static constexpr auto tableRows = Grid_t::st_Rows(
    header.Height(2),
    Grid_t::st_Items(Data_t::rows, row.Height(3))
);

static constexpr auto fixedColumns = Grid_t::st_Grid(
    Grid_t::st_Columns(
        Columns_t::rank.Width(2),
        Columns_t::fullName.Width(5),
        Columns_t::position.Width(4)
    ),
    tableRows
);

const auto twoRows = fixedColumns.Create(Data_t::rows.Count(2));
```

```text
      2         5          4
   ┌─────┬───────────┬───────────┐
 2 │ Зв. │    ФИО    │ Должность │
   ├─────┼───────────┼───────────┤
 3 │     │           │           │
   ├─────┼───────────┼───────────┤
 3 │     │           │           │
   └─────┴───────────┴───────────┘
```

Получилась область 11 × 8. Заголовок объявлен отдельно и не входит в `Count(2)`. В этом примере рассчитана только геометрия. При загрузке строк через `TableLayoutDesc` порядок колонок результата задаёт декларация.

### Обе оси зависят от данных

[TableData.h](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Table/TableData.h) объявляет два источника с разными идентификаторами. Для колонок передадим имена через `Keys`, для строк достаточно количества.

```cpp
static constexpr auto dynamic = Grid_t::st_Grid(
    Grid_t::st_Columns(
        Grid_t::st_Items(Data_t::columns, column.Width(2))
    ),
    tableRows
);

static constexpr std::wstring_view names[]{ L"rank", L"fullName", L"position" };
const auto regular = dynamic.Create(
    Data_t::columns.Keys(names),
    Data_t::rows.Count(2)
);
```

Три имени дают три колонки шириной 2. При том же количестве строк область теперь занимает 6 × 8.

### Индивидуальные размеры по ключу и индексу

```cpp
static constexpr auto customized = Grid_t::st_Grid(
    Grid_t::st_Columns(
        Grid_t::st_Items(Data_t::columns, column.Width(2))
            .ForKey(L"fullName", column.Width(5))
            .ForKey(L"position", column.Width(4))
    ),
    Grid_t::st_Rows(
        header.Height(2),
        Grid_t::st_Items(Data_t::rows, row.Height(3))
            .At(0, row.Height(5))
    )
);

const auto result = customized.Create(
    Data_t::columns.Keys(names),
    Data_t::rows.Count(2)
);
const auto firstNameCell = result.GetArea(1, 1);
```

| Правило | Результат на этих данных |
|---|---|
| `column.Width(2)` | Колонка rank сохраняет ширину 2 |
| `.ForKey(L"fullName", ...)` | Ширина 5 следует за именем колонки даже при перестановке |
| `.ForKey(L"position", ...)` | Ширина 4 |
| `header.Height(2)` | Верхняя строка занимает 2 деления |
| `.At(0, row.Height(5))` | Первая строка данных занимает 5 делений |
| `row.Height(3)` | Следующая строка занимает 3 деления |

Итого 11 × 10. `At(0)` считает от начала повторения, а `GetArea(1, 1)` — от начала всей сетки с заголовком. Поэтому первая ячейка ФИО в данных имеет область `{ 2, 2, 5, 5 }`. При совпадении нескольких правил побеждает последнее. Для `ForKey` нужны ключи, одного `Count` недостаточно.

### Как таблица кандидатов совпадает с полями формы

В [CandidatesTableComposition.p.h](../../Sources/PersonalEventsBuilder.Core/Presentation/Workspace/Composition/CandidatesTableComposition.p.h) фиксированные колонки используют границы полей основной строки формы. Ниже показаны первые пять колонок основной группы. Все пять получают значения из ШПО. Код и название должности занимают отдельные колонки.

```cpp
using Fields_t = definitions::Composition::Form_t::Fields;

static constexpr auto candidateColumns = Grid_t::st_Columns(
    Columns_t::rank.AlignHorizontallyTo(
        Form_t::primary.GetHorizontalRange(Fields_t::rank)
    ),
    Columns_t::fullName.AlignHorizontallyTo(
        Form_t::primary.GetHorizontalRange(Fields_t::name)
    ),
    Columns_t::taxId.AlignHorizontallyTo(
        Form_t::primary.GetHorizontalRange(Fields_t::taxId)
    ),
    Columns_t::positionCode.AlignHorizontallyTo(
        Form_t::primary.GetHorizontalRange(Fields_t::positionCode)
    ),
    Columns_t::position.AlignHorizontallyTo(
        Form_t::primary.GetHorizontalRange(Fields_t::positionTitle)
    )
);

static constexpr auto candidateRows = Grid_t::st_Rows(
    header.Height(5),
    Grid_t::st_Items(Data_t::rows, row.Height(6))
);

static constexpr table::TableLayoutDesc candidates{
    enums::RegionId::CandidatesTable,
    Grid_t::st_Grid(candidateColumns, candidateRows),
};

static constexpr auto candidateGroups = Grid_t::st_Compose(
    Grid_t::st_Primary(Group_t::Candidates, candidates)
);
```

```text
Форма, первые пять полей
┌────────┬────────┬────────┬────────┬────────┐
│ Звание │  ФИО   │  ИНН   │  Код   │Название│
└────────┴────────┴────────┴────────┴────────┘
Таблица кандидатов
┌────────┬────────┬────────┬────────┬────────┐
│ Звание │  ФИО   │  ИНН   │  Код   │Посада  │
├────────┼────────┼────────┼────────┼────────┤
│        │        │        │        │        │
└────────┴────────┴────────┴────────┴────────┘
```

В результирующей таблице у каждой колонки есть свои ячейки. Пустая подпись `.caption = L""` скрывает техническое имя в заголовке. Если убрать `positionCode` из списка и привязать должность через `GetHorizontalSpan` к коду и названию, останутся четыре колонки.

`Grid_t::Item_t` (алиас `elements::GridItem` в `GridCompositor`) добавляет к описанию поля или колонки операции размещения. Для подключения объявите внутри описания `using GridItemTag_crtp_t = framework::grid::elements::GridItemTag;`. Концепт `IsGridItemDesc` проверяет точное совпадение типа маркера. Тип `.value` выводится до подключения `GridElement`, чтобы IntelliSense мог разобрать именованные инициализаторы C++20.

`TableColumnLayoutDesc` объединяет пустые колонки, пути DataTransfer и колонки Excel. `.name` задаёт техническое имя результата, `.value` задаёт источник. Для пути DataTransfer укажите непустое `.name`. Без `.value` ячейки остаются пустыми даже при совпадении имени с колонкой источника.

| Декларация колонки | Что попадает в ячейки | Имя результата |
|---|---|---|
| `{ .name = L"taxId", .value = Entities::candidate / &data::Personal::taxId }` | ИПН выбранной строки кандидатов | `taxId` |
| `{ .value = excel::core::Column{ .name = L"ПІБ", .alias = L"fullName" } }` | Значения из колонки запроса `fullName` | `fullName` |
| `{ .value = excel::core::Columns::At(1) }` | Значения второй колонки | Имя из метаданных источника после загрузки |
| `{ .name = L"incomingDate" }` | Пустые строки | `incomingDate` |
| `{}` | Пустые строки | Первое свободное имя `Column1`, `Column2` и далее |

Индекс отсчитывается с нуля. При наличии имени и псевдонима поиск в результате запроса использует `ResultName()`. Явные имена резервируются до автоматической нумерации. Пропуск диапазона в геометрии сам по себе колонку не создаёт.

### Привязка к полям выбранного режима

`FormComposition::primary.GetHorizontalRange(...)` сразу возвращает диапазон внутри основной строки. У всей композиции групп `FormComposition::composition.GetHorizontalRange(...)` возвращает ссылку на диапазон. Её можно сохранить в `constexpr` и получить координаты после размещения формы.

```cpp
static constexpr auto columns = Grid_t::st_Columns(
    eventPlace.AlignHorizontallyTo(
        FormComposition::composition.GetHorizontalRange(definitions::Event::Fields::eventPlace).Optional()
    ),
    definitions::Composition::Candidates_t::Columns::rank.AlignHorizontallyTo(
        FormComposition::composition.GetHorizontalRange(definitions::Composition::Form_t::Fields::rank)
    ),
    documentType.AlignHorizontallyTo(
        FormComposition::composition.GetHorizontalRange(enums::GroupId::Form, definitions::Event::Fields::documentType)
    )
);
```

- Если в режиме нет поля места события, `.Optional()` исключает колонку целиком. Если поле есть, колонка занимает его диапазон даже при пустых данных.
- Звание обязательно. При отсутствии поля создание раскладки завершится ошибкой.
- Тип документа встречается в нескольких группах. Указываем основную группу явно. Третий аргумент выбирает экземпляр группы, по умолчанию используется экземпляр с номером 0.

Неизвестное поле и неоднозначная ссылка остаются ошибками с `.Optional()`. Для вертикальной оси работают `GetVerticalRange` и `AlignVerticallyTo`.

В схеме ниже точка обозначает самостоятельную колонку без исходных данных, цифры — порядковые номера колонок данных, вертикальные черты отделяют группы формы.

```text
                            Left   Primary                     Right
Убытие на лечение                | 1 2 3 4 5 · · · · · · · · | ·
Прибытие из ежегодного отпуска · | 1 2 3 4 5 · · · · · · · · | ·
С лечения в лечебный отпуск    · | 1 2 3 4 5 · · · · · · · · | · ·
```

### Обновление отображаемой таблицы

`Workspace::UpdateCandidates` принимает готовую выборку в Core и заменяет данные таблицы целиком. WinUI получает раскладку `nt_workspace.Candidates` через WinRT. [Поиск по ШПО](FormFields.md#поиск-кандидатов) использует поле, в котором подтверждён ввод. Для `ПІБ` заполняются звание, ФИО, ИПН, код и название должности. Для `Рапорт.ПІБ` заполняются только `reportRank`, `reportName` и `reportPositionCode`. Для поиска по ИПН используются те же колонки, что и для `ПІБ`. В `.value` колонки указан путь к свойству `Personal`. `TableContent::SetRows` читает только пути выбранного источника (`candidate` или `reportingCandidate`). Скрытые значения остаются в Core. При смене поля остальные ячейки результата остаются пустыми.

У формы и таблицы отдельные раскладки в `Workspace`. Их связывают общие координаты. При поступлении данных `TableContent::SetData` обновляет внутреннюю геометрию. Следующий `Arrange()` учитывает новую высоту региона при размещении соседних групп.

## 8. Где заканчивается декларация

| Уровень | Роль |
|---|---|
| `GridElement` и `GridBinding` | Какой элемент разместить и какие размеры или диапазоны ему задать |
| `GridItems` | Какой шаблон повторить, сколько раз и с какими исключениями |
| `GridStack` и `GridMatrix` | Как расположить части внутри одного блока |
| `GridGroupComposition` | Какие самостоятельные группы связаны и где их размещать |
| `GroupLayout` в PEB | Какие экземпляры сейчас существуют и какое состояние они сохраняют |

Стек и матрица удовлетворяют контракту `IsGridComposition`. `VisitElements` перечисляет декларации, `Create` возвращает отдельный снимок `GridGeometry`, а `Arrange` выполняет расчёт с учётом входных данных и измерения динамических элементов.

Подробности о координатах, пересечениях, размещении групп и передаче геометрии в WinUI собраны в [справке по сквозной сетке](GridLayout.md).