# Udk Pipeline

[Pipeline.h](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h) содержит типизированные узлы и контекст исполнения. [Pipeline.cpp](../../Tests/PersonalEventsBuilder/Pipeline.cpp) содержит полный пример с окном и камерами. Варианты ниже используют его объявления и C++20.

`Pipeline` хранит функцию. Во время компиляции проверяются направления портов, контракты соседних узлов и типы результатов операций. При вызове `Execute` обычный C++ определяет последовательность действий. Инфраструктура не строит статическую карту всех путей через произвольную лямбду.

## 1. Как объявить и привязать модуль

```cpp
struct Size {
    int width;
    int height;
};

struct ISize {
    using Value_t = Size;
};

struct IAspectRatio {
    using Value_t = double;
};

struct Window {
    struct Entities {
        static constexpr dt::TransferEntityDesc<Size> size{};
    };

    struct Outputs {
        static constexpr auto outSize = pipeline::Output<ISize>(Entities::size);
    };
};
constexpr pipeline::Module<Window> window{};
```

`Module` открывает имена из `Inputs`, `Outputs` и `Operations`. Дескриптор указывает на место хранения данных. Тип контракта задаёт смысл порта, а `Value_t` задаёт тип данных. Два контракта с одинаковым `Value_t` остаются разными типами.

У порта `Contract_t` обозначает контракт, а `Root_t` — тип привязанного объекта. В PEB шаблон `CandidateRows` дополнительно требует `Table_t` от контракта источника Excel.

```cpp
constexpr auto resizeUI = pipeline::Pipeline{
    [](pipeline::Flow& flow) {
        flow.Node<void, ISize>(window.outSize)
            .Node<ISize, void>(ui.inSize);
    }
};

const Size size{ 800, 400 };
Size displayed{};
pipeline::Flow flow;
flow.Bind(window.outSize, size);
flow.Bind(ui.inSize, displayed);
resizeUI.Execute(flow);
```

Порядок вызовов `Bind` свободный. Ключом служит адрес корневого дескриптора, поэтому два объекта типа `Size` различимы. Порты с одним корнем используют общую привязку. Для пути к полю передавайте весь корневой объект. Повторная привязка, отсутствие объекта при обращении и запись в константный объект приводят к `std::invalid_argument`.

Для синхронного сценария с двумя корнями есть сокращение.

```cpp
constexpr auto route = resizeUI.Between(window.outSize, ui.inSize);
route.Execute(size, displayed);
```

В PEB этот приём применён в [Composition](../../Sources/PersonalEventsBuilder.Core/Definitions/Composition.p.h). `Between` создаёт локальный контекст на один вызов и публикует порты через `Source()` и `Target()`. Оно не проверяет тело произвольной функции. Если она обращается к третьему корню, передайте собственный `Flow` через обычный `Execute`.

## 2. Линейная цепочка и именованный результат

```cpp
constexpr auto update = pipeline::Pipeline{
    [](pipeline::Flow& flow) {
        const auto size = flow.Node<void, ISize>(window.outSize);
        const auto ratio = size.Node<ISize, IAspectRatio>(
            viewport.inSize,
            viewport.calculateAspectRatio,
            viewport.outAspectRatio
        );
        ratio.Node<IAspectRatio, void>(camera.inAspectRatio);
    }
};
```

Привяжите `viewport.inSize` к экземпляру `Projection`. Этот же корень содержит `viewport.outAspectRatio`. Узел запишет вход, прочитает сохранённое значение, выполнит операцию и запишет результат в выход. При исключении предыдущие записи автоматически не откатываются.

Если промежуточное состояние не требуется, передайте только операцию.

```cpp
const auto ratio = size.Node<ISize, IAspectRatio>(viewport.calculateAspectRatio);
```

## 3. Ветвление и вложенный конвейер

```cpp
using Flow_t = pipeline::Flow;
using SizeValue_t = pipeline::Value<ISize>;

constexpr auto updateCamera = pipeline::Pipeline{
    [](SizeValue_t size) {
        size.Node<ISize, IAspectRatio>(
            viewport.inSize,
            viewport.calculateAspectRatio,
            viewport.outAspectRatio
        ).Node<IAspectRatio, void>(camera.inAspectRatio);
    }
};

constexpr auto layout = pipeline::Pipeline{
    [](Flow_t& flow) {
        const auto size = flow.Node<void, ISize>(window.outSize);
        size.Node<ISize, void>(updateCamera);
        const auto mini = size.Node<ISize, ISize>(
            minimap.inSize,
            minimap.scale,
            minimap.outSize
        );
        mini.Node<ISize, void>(ui.inSize);
        return flow.Join(size, mini);
    }
};
```

Вызовы от одного `size` выполняются последовательно. Основная камера получает исходный размер, мини-карта уменьшает его в четыре раза. Вложенный конвейер принимает `Value<ISize>` по значению и использует тот же контекст. Входной и выходной контракты видны в месте подключения. Для динамического числа камер передавайте конкретный объект через `Instance`.

```cpp
const Size size{ 800, 400 };
Projection projection{};
double ratio{};
Size scaled{}, mini{};
Flow_t flow;
flow.Bind(window.outSize, size);
flow.Bind(viewport.inSize, projection);
flow.Bind(camera.inAspectRatio, ratio);
flow.Bind(minimap.inSize, scaled);
flow.Bind(ui.inSize, mini);

const auto sizes = layout.Execute(flow);
assert(projection.size.width == 800 && ratio == 2.0);
assert(mini.width == 200 && mini.height == 100);
assert(std::get<0>(sizes.data).width == 800 && std::get<1>(sizes.data).width == 200);

const auto ratioValue = sizes.Node<pipeline::Inputs<ISize, ISize>, IAspectRatio>([](const auto& sizes) {
    return static_cast<double>(std::get<0>(sizes).width) / std::get<1>(sizes).width;
});
std::vector<double> cameras(3);
for (auto& instance : cameras) {
    ratioValue.Node<IAspectRatio, void>(pipeline::Instance{ camera.inAspectRatio, instance });
}
assert(cameras == std::vector<double>(3, 4.0));
```

`Join` объединяет уже полученные значения одного контекста в кортеж. Порядок контрактов совпадает с порядком аргументов. В примере выше отношение ширины исходного окна к ширине мини-карты равно четырём. Ожидание задач и их параллельный запуск в `Join` не входят.

## 4. Ожидание выбора и условная маршрутизация

В [тесте](../../Tests/PersonalEventsBuilder/Pipeline.cpp) объект `Selection` хранит продолжение корутины до вызова `Select`. У селектора два разных корня. Привяжите `selector.inSize` к объекту `Size`, а `selector.outMode` к объекту `Mode`.

```cpp
constexpr auto resize = pipeline::Pipeline{
    [](Flow_t& flow, Selection& selection) -> pipeline::Task<void> {
        const auto size = flow.Node<void, ISize>(window.outSize);
        const auto select = [&selection](const Size& preview) -> pipeline::Task<Mode> {
            const auto mode = co_await selection;
            assert(preview.width == 800);
            co_return mode;
        };
        const auto mode = co_await size.Node<ISize, IMode>(
            selector.inSize,
            select,
            selector.outMode
        );
        switch (mode.data) {
            case Mode::Both:
            case Mode::Main:
                size.Node<ISize, void>(updateCamera);
                if (mode.data == Mode::Main) {
                    co_return;
                }
                [[fallthrough]];
            case Mode::Mini:
                size.Node<ISize, ISize>(minimap.inSize, minimap.scale, minimap.outSize)
                    .Node<ISize, void>(ui.inSize);
                break;
            case Mode::Cancel:
                co_return;
        }
    }
};
```

`Main` обновляет основную камеру, `Mini` обновляет мини-карту, `Both` выполняет обе ветви. Выбор `Cancel` завершает сценарий без записи в камеры. Проверка ширины 800 внутри операции нужна только тесту.

```cpp
Selection selection;
auto task = resize.Execute(flow, selection);
task.Start();
assert(!task.Done() && selection.pending && preview.width == 800);
assert(ratio == 0 && mini.width == 0);
size.width = 1600;
selection.Select(mode);
assert(task.Done());
task.Result();
```

`Value<T>` хранит копию значения и ссылку на `Flow`. После ожидания `size.data.width` по-прежнему равно 800. Для актуальной ширины выполните `flow.Node<void, ISize>(window.outSize)` ещё раз. Если значение само является представлением, например Excel RowView, копия всё ещё ссылается на исходную таблицу. Таблица должна оставаться живой.

## 5. Повторное ожидание после ошибки

```cpp
constexpr auto retry = pipeline::Pipeline{
    [](Flow_t& flow, int& attempts) -> pipeline::Task<void> {
        const auto render = [&attempts]() -> pipeline::Task<double> {
            if (++attempts == 1) {
                throw std::runtime_error("Device lost");
            }
            co_return 1.5;
        };
        for (;;) {
            try {
                const auto ratio = co_await flow.Node<void, IAspectRatio>(render);
                ratio.Node<IAspectRatio, void>(camera.inAspectRatio);
                co_return;
            } catch (const std::runtime_error&) {
                if (attempts > 1) {
                    throw;
                }
            }

            co_await flow.Node<void, void>([]() -> pipeline::Task<void> { co_return; });
        }
    }
};
```

Операция без данных использует `Node<void, void>`. Восстановление выполняется после блока `catch`, поскольку C++ запрещает `co_await` внутри обработчика исключения. Второй сбой передаётся вызывающему коду.

## 6. Время жизни

- [Task](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Task.h) запускается один раз через `Start()` либо `co_await`. Владелец запущенной задачи проверяет `Done()` и один раз вызывает `Result()`, чтобы получить результат или исключение.
- Держите конвейер, контекст, привязанные объекты и все заимствованные аргументы живыми до завершения. Вход корутины дочернего конвейера принимайте по значению. Для независимых запусков создавайте отдельные контексты.
- Задача не управляет потоками и подписками. Продолжение выполняется в потоке, вызвавшем возобновление. Перед уничтожением приостановленной задачи отсоедините внешнее событие, чтобы оно не возобновило уничтоженную корутину. Выбор режима Cancel в примере является обычным результатом события.
- При повторном изменении окна приложение само определяет, какой результат ещё актуален. Перед записью можно сравнить номер запуска с текущим номером окна. В примере каждый запуск обрабатывает собственный снимок.