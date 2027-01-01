# Udk Pipeline

[Pipeline.h](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h) содержит типизированные узлы и операции над результатами. [Pipeline.cpp](../../Tests/PersonalEventsBuilder/Pipeline.cpp) содержит полный пример с окном и камерами. Варианты ниже используют его объявления и C++20.

`Pipeline<TInput, TOutput>` объявляет контракт именованного сценария через `Input_t` и `Output_t`. Производный класс реализует `Execute`. При подключении через `Node` компилятор проверяет открытое наследование, вход и результат метода. Условия и порядок вызовов задаются в теле обычного метода C++.

| Вид узла | Вход | Синхронный результат | Асинхронный результат |
|---|---|---|---|
| Оператор | `const TInput::Value_t&` | `TOutput::Value_t` | `async::CoTask<TOutput::Value_t>` |
| Именованный конвейер | `Value<TInput>` | `Value<TOutput>` | `async::CoTask<Value<TOutput>>` |

При выходе `void` метод возвращает `void` или `async::CoTask<void>`. Для входа `void` сценарий и оператор вызываются без аргументов. Передавайте именованный экземпляр сценария в `Node` и сохраняйте его до завершения задачи. Вход асинхронного сценария принимайте по значению, чтобы он пережил приостановку.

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

У порта `Contract_t` обозначает контракт, а `Root_t` — тип привязанного объекта.

```cpp
const auto size = Size{ 800, 400 };
auto displayedSize = Size{};
pipeline::Node<void, ISize>(size >> window.outSize)
    .Node<ISize, void>(ui.inSize >> displayedSize);
```

Оператор `>>` передаёт узлу ссылку на экземпляр. Источник допускает чтение из константного объекта. Для записи требуется изменяемый объект. Для пути к полю передавайте весь корневой объект. Вложенный конвейер может хранить нужные экземпляры в своих полях.

В [поиске PEB](../../Sources/PersonalEventsBuilder.Core/Pipelines/SearchCandidatesPipeline.p.cpp) корутина хранит преобразованные строки между событиями. Каждая строка поступает в `pipeline::Node` через `row >> nodePersonnel.outRow`. Порт назначения получает экземпляр черновика через `nodeDraft.inPerson >> eventData` или `nodeDraft.inReportAuthor >> eventData` внутри транзакции редактирования.

## 2. Линейная цепочка и именованный результат

```cpp
auto projection = Projection{};
double ratio{};
const auto value = pipeline::Node<void, ISize>(size >> window.outSize);
const auto result = value.Node<ISize, IAspectRatio>(
    viewport.inSize >> projection,
    viewport.opCalculateAspectRatio,
    projection >> viewport.outAspectRatio
);
result.Node<IAspectRatio, void>(camera.inAspectRatio >> ratio);
```

Привяжите `viewport.inSize` к экземпляру `Projection`. Этот же корень содержит `viewport.outAspectRatio`. Узел запишет вход, прочитает сохранённое значение, выполнит операцию и запишет результат в выход. При исключении предыдущие записи автоматически не откатываются.

Если промежуточное состояние не требуется, передайте только операцию.

```cpp
const auto result = value.Node<ISize, IAspectRatio>(viewport.opCalculateAspectRatio);
```

## 3. Ветвление и вложенный конвейер

```cpp
using SizeValue_t = pipeline::Value<ISize>;

struct UpdateCameraPipeline : pipeline::Pipeline<ISize, void> {
    Projection projection{};
    double ratio{};

    void Execute(SizeValue_t size) {
        size.Node<ISize, IAspectRatio>(
            viewport.inSize >> this->projection,
            viewport.opCalculateAspectRatio,
            this->projection >> viewport.outAspectRatio
        ).Node<IAspectRatio, void>(camera.inAspectRatio >> this->ratio);
    }
};

struct LayoutPipeline : pipeline::Pipeline<void, pipeline::Inputs<ISize, ISize>> {
    using MyBase_t = pipeline::Pipeline<void, pipeline::Inputs<ISize, ISize>>;

    Size sourceSize{};
    Size scaledSize{};
    Size displayedSize{};
    UpdateCameraPipeline updateCameraPipeline;

    pipeline::Value<MyBase_t::Output_t> Execute() {
        const auto size = pipeline::Node<void, ISize>(this->sourceSize >> window.outSize);
        size.Node<ISize, void>(this->updateCameraPipeline);
        const auto mini = size.Node<ISize, ISize>(
            minimap.inSize >> this->scaledSize,
            minimap.opScale,
            this->scaledSize >> minimap.outSize
        );
        mini.Node<ISize, void>(ui.inSize >> this->displayedSize);
        return pipeline::Join(size, mini);
    }
};
```

Вызовы от одного `size` выполняются последовательно. Основная камера получает исходный размер, мини-карта уменьшает его в четыре раза. Вложенный конвейер принимает `Value<ISize>` по значению. Входной и выходной контракты видны в месте подключения. Для динамического числа камер передавайте конкретный объект через `camera.inAspectRatio >> instance`.

```cpp
const auto size = Size{ 800, 400 };
LayoutPipeline layoutPipeline;
layoutPipeline.sourceSize = size;
const auto sizes = pipeline::Node<void, LayoutPipeline::Output_t>(layoutPipeline);
assert(layoutPipeline.updateCameraPipeline.projection.size.width == 800 && layoutPipeline.updateCameraPipeline.ratio == 2.0);
assert(layoutPipeline.displayedSize.width == 200 && layoutPipeline.displayedSize.height == 100);
assert(std::get<0>(sizes.data).width == 800 && std::get<1>(sizes.data).width == 200);

const auto ratioValue = sizes.Node<pipeline::Inputs<ISize, ISize>, IAspectRatio>([](const auto& sizes) {
    return static_cast<double>(std::get<0>(sizes).width) / std::get<1>(sizes).width;
});
auto cameras = std::vector<double>(3);
for (auto& instance : cameras) {
    ratioValue.Node<IAspectRatio, void>(camera.inAspectRatio >> instance);
}
assert(cameras == std::vector<double>(3, 4.0));
```

`pipeline::Join` объединяет в кортеж готовые значения, в том числе результаты независимых цепочек. Порядок контрактов совпадает с порядком аргументов. В примере выше отношение ширины исходного окна к ширине мини-карты равно четырём. Ожидание задач и их параллельный запуск в `Join` не входят.

## 4. Ожидание выбора и условная маршрутизация

В [тесте](../../Tests/PersonalEventsBuilder/Pipeline.cpp) объект `Selection` хранит продолжение корутины до вызова `Select`. У селектора два разных корня. Привяжите `selector.inSize` к объекту `Size`, а `selector.outMode` к объекту `Mode`.

```cpp
struct ResizePipeline : pipeline::Pipeline<void, void> {
    Size sourceSize{ 800, 400 };
    Size previewSize{};
    Size scaledSize{};
    Size displayedSize{};
    Mode selectedMode{};
    UpdateCameraPipeline updateCameraPipeline;
    Selection selection;

    async::CoTask<void> Execute() {
        const auto size = pipeline::Node<void, ISize>(this->sourceSize >> window.outSize);
        const auto select = [this](const Size& inputSize) -> async::CoTask<Mode> {
            const auto mode = co_await this->selection;
            assert(inputSize.width == 800);
            co_return mode;
        };
        const auto mode = co_await size.Node<ISize, IMode>(
            selector.inSize >> this->previewSize,
            select,
            this->selectedMode >> selector.outMode
        );
        switch (mode.data) {
            case Mode::Both:
            case Mode::Main:
                size.Node<ISize, void>(this->updateCameraPipeline);
                if (mode.data == Mode::Main) {
                    co_return;
                }
                [[fallthrough]];
            case Mode::Mini:
                size.Node<ISize, ISize>(minimap.inSize >> this->scaledSize, minimap.opScale, this->scaledSize >> minimap.outSize)
                    .Node<ISize, void>(ui.inSize >> this->displayedSize);
                break;
            case Mode::Cancel:
                co_return;
        }
    }
};
```

`Main` обновляет основную камеру, `Mini` обновляет мини-карту, `Both` выполняет обе ветви. Выбор `Cancel` завершает сценарий без записи в камеры. Проверка ширины 800 внутри операции нужна только тесту.

```cpp
ResizePipeline resizePipeline;
auto coTask = pipeline::Node<void, void>(resizePipeline);
coTask.Start();
assert(!coTask.Done() && resizePipeline.selection.pending && resizePipeline.previewSize.width == 800);
assert(resizePipeline.updateCameraPipeline.ratio == 0 && resizePipeline.displayedSize.width == 0);
resizePipeline.sourceSize.width = 1600;
resizePipeline.selection.Select(mode);
assert(coTask.Done());
coTask.Result();
```

`Value<T>` хранит копию значения. После ожидания `size.data.width` по-прежнему равно 800. Для актуальной ширины выполните `pipeline::Node<void, ISize>(resizePipeline.sourceSize >> window.outSize)` ещё раз. Если значение само является представлением, например Excel RowView, копия всё ещё ссылается на исходную таблицу. Таблица должна оставаться живой.

## 5. Повторное ожидание после ошибки

```cpp
struct RetryPipeline : pipeline::Pipeline<void, void> {
    double ratio{};
    int attempts{};

    async::CoTask<void> Execute() {
        const auto render = [this]() -> async::CoTask<double> {
            if (++this->attempts == 1) {
                throw std::runtime_error("Device lost");
            }
            co_return 1.5;
        };
        for (;;) {
            try {
                const auto ratio = co_await pipeline::Node<void, IAspectRatio>(render);
                ratio.Node<IAspectRatio, void>(camera.inAspectRatio >> this->ratio);
                co_return;
            } catch (const std::runtime_error&) {
                if (this->attempts > 1) {
                    throw;
                }
            }

            co_await pipeline::Node<void, void>([]() -> async::CoTask<void> { co_return; });
        }
    }
};
```

Операция без данных использует `Node<void, void>`. Восстановление выполняется после блока `catch`, поскольку C++ запрещает `co_await` внутри обработчика исключения. Второй сбой передаётся вызывающему коду.

## 6. Асинхронный дочерний конвейер

```cpp
struct ScaleAsyncPipeline : pipeline::Pipeline<ISize, ISize> {
    async::CoEvent<int> divisorCoEvent;

    async::CoTask<SizeValue_t> Execute(SizeValue_t size) {
        const int factor = co_await this->divisorCoEvent;
        size.data.width /= factor;
        size.data.height /= factor;
        co_return size;
    }
};
```

```cpp
ScaleAsyncPipeline scaleAsyncPipeline;
auto pendingCoTask = pipeline::Node<void, ISize>(size >> window.outSize).Node<ISize, ISize>(scaleAsyncPipeline);
pendingCoTask.Start();
scaleAsyncPipeline.divisorCoEvent.Send(2);
const auto half = pendingCoTask.Result();
```

Внутри другой корутины используйте `co_await size.Node<ISize, ISize>(scaleAsyncPipeline)`. Одно событие [CoEvent](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Async/CoEvent.h) обслуживает одного ожидающего в потоке владельца. Уничтожение ожидающей задачи отсоединяет её от события. Само событие должно жить дольше ожидания.

## 7. Время жизни

- [CoTask](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Udk/Async/CoTask.h) запускается один раз через `Start()` либо `co_await`. Владелец запущенной задачи проверяет `Done()` и один раз вызывает `Result()`, чтобы получить результат или исключение.
- Держите конвейер, привязанные объекты и все заимствованные аргументы живыми до завершения. Вход корутины дочернего конвейера принимайте по значению.
- Задача не управляет потоками и подписками. Продолжение выполняется в потоке, вызвавшем возобновление. Перед уничтожением приостановленной задачи отсоедините внешнее событие, чтобы оно не возобновило уничтоженную корутину. Выбор режима Cancel в примере является обычным результатом события.
- При повторном изменении окна приложение само определяет, какой результат ещё актуален. Перед записью можно сравнить номер запуска с текущим номером окна. В примере каждый запуск обрабатывает собственный снимок.