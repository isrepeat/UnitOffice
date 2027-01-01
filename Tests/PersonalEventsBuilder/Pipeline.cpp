#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h"
#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Async/CoEvent.h"

#include <cassert>
#include <vector>

namespace pipeline = unitoffice::personaleventsbuilder::core::udk::pipeline;
namespace async = unitoffice::personaleventsbuilder::core::udk::async;
namespace dt = unitoffice::datatransfer::core;

namespace {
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

    struct Projection {
        Size size;
        double ratio;
    };

    struct Viewport {
        struct Entities {
            static constexpr dt::TransferEntityDesc<Projection> projection{};
            static constexpr auto size = projection / &Projection::size;
            static constexpr auto ratio = projection / &Projection::ratio;
        };

        struct Operations {
            static constexpr auto opCalculateAspectRatio = [](const Size& size) {
                return static_cast<double>(size.width) / size.height;
            };
        };

        struct Inputs {
            static constexpr auto inSize = pipeline::Input<ISize>(Entities::size);
        };

        struct Outputs {
            static constexpr auto outAspectRatio = pipeline::Output<IAspectRatio>(Entities::ratio);
        };
    };

    struct Camera {
        struct Entities {
            static constexpr dt::TransferEntityDesc<double> ratio{};
        };

        struct Inputs {
            static constexpr auto inAspectRatio = pipeline::Input<IAspectRatio>(Entities::ratio);
        };
    };

    struct Minimap {
        struct Entities {
            static constexpr dt::TransferEntityDesc<Size> size{};
        };

        struct Operations {
            static constexpr auto opScale = [](const Size& size) {
                return Size{ size.width / 4, size.height / 4 };
            };
        };

        struct Inputs {
            static constexpr auto inSize = pipeline::Input<ISize>(Entities::size);
        };

        struct Outputs {
            static constexpr auto outSize = pipeline::Output<ISize>(Entities::size);
        };
    };

    struct UI {
        struct Entities {
            static constexpr dt::TransferEntityDesc<Size> size{};
        };

        struct Inputs {
            static constexpr auto inSize = pipeline::Input<ISize>(Entities::size);
        };
    };

    constexpr pipeline::Module<Window> window{};
    constexpr pipeline::Module<Viewport> viewport{};
    constexpr pipeline::Module<Camera> camera{};
    constexpr pipeline::Module<Minimap> minimap{};
    constexpr pipeline::Module<UI> ui{};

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

    template<class TValue>
    concept AcceptsRatio = requires(TValue value, double& ratio) {
        value.template Node<IAspectRatio, void>(camera.inAspectRatio >> ratio);
    };

    template<class TValue>
    concept AcceptsOutputAsInput = requires(TValue value, Size& size) {
        value.template Node<ISize, void>(size >> window.outSize);
    };

    static_assert(!AcceptsRatio<SizeValue_t>);
    static_assert(!AcceptsOutputAsInput<SizeValue_t>);
    static_assert(AcceptsRatio<pipeline::Value<IAspectRatio>>);

    struct ScaleAsyncPipeline : pipeline::Pipeline<ISize, ISize> {
        async::CoEvent<int> divisorCoEvent;

        async::CoTask<SizeValue_t> Execute(SizeValue_t size) {
            const int factor = co_await this->divisorCoEvent;
            size.data.width /= factor;
            size.data.height /= factor;
            co_return size;
        }
    };

    struct WrongResultPipeline : pipeline::Pipeline<ISize, void> {
        int Execute(SizeValue_t) const;
    };

    template<class TPipeline>
    concept CanUpdate = requires(SizeValue_t size, TPipeline& pipeline) {
        size.Node<ISize, void>(pipeline);
    };

    static_assert(CanUpdate<UpdateCameraPipeline>);
    static_assert(!CanUpdate<WrongResultPipeline>);
    static_assert(!CanUpdate<LayoutPipeline>);
    static_assert(!CanUpdate<ScaleAsyncPipeline>);

    enum class Mode { Main, Mini, Both, Cancel };

    struct IMode {
        using Value_t = Mode;
    };

    struct Selection {
        std::coroutine_handle<> pending{};
        Mode mode{ Mode::Cancel };

        bool await_ready() const noexcept { return false; }
        void await_suspend(std::coroutine_handle<> handle) { this->pending = handle; }
        Mode await_resume() const noexcept { return this->mode; }

        void Select(Mode mode) {
            this->mode = mode;
            std::exchange(this->pending, {}).resume();
        }
    };

    struct Selector {
        struct Entities {
            static constexpr dt::TransferEntityDesc<Size> size{};
            static constexpr dt::TransferEntityDesc<Mode> mode{};
        };

        struct Inputs {
            static constexpr auto inSize = pipeline::Input<ISize>(Entities::size);
        };

        struct Outputs {
            static constexpr auto outMode = pipeline::Output<IMode>(Entities::mode);
        };
    };

    constexpr pipeline::Module<Selector> selector{};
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

    void CheckSelection(Mode mode) {
        ResizePipeline resizePipeline;
        auto coTask = pipeline::Node<void, void>(resizePipeline);
        coTask.Start();
        assert(!coTask.Done() && resizePipeline.selection.pending && resizePipeline.previewSize.width == 800);
        assert(resizePipeline.updateCameraPipeline.ratio == 0 && resizePipeline.displayedSize.width == 0);
        resizePipeline.sourceSize.width = 1600;
        resizePipeline.selection.Select(mode);
        assert(coTask.Done());
        coTask.Result();
        assert(resizePipeline.selectedMode == mode);
        assert(resizePipeline.updateCameraPipeline.ratio == (mode == Mode::Main || mode == Mode::Both ? 2.0 : 0.0));
        assert(resizePipeline.displayedSize.width == (mode == Mode::Mini || mode == Mode::Both ? 200 : 0));
    }
}

int main() {
    const Size size{ 800, 400 };

    const auto other = Size{ 320, 240 };
    auto displayedSize = Size{};
    pipeline::Node<void, ISize>(other >> window.outSize)
        .Node<ISize, void>(ui.inSize >> displayedSize);
    assert(displayedSize.width == 320 && displayedSize.height == 240);

    const auto independent = pipeline::Join(
        pipeline::Node<void, ISize>(size >> window.outSize),
        pipeline::Node<void, ISize>(other >> window.outSize)
    );
    assert(std::get<0>(independent.data).width == 800 && std::get<1>(independent.data).width == 320);

    ScaleAsyncPipeline scaleAsyncPipeline;
    {
        auto abandonedCoTask = pipeline::Node<void, ISize>(size >> window.outSize).Node<ISize, ISize>(scaleAsyncPipeline);
        abandonedCoTask.Start();
        assert(!abandonedCoTask.Done());
    }
    auto pendingCoTask = pipeline::Node<void, ISize>(size >> window.outSize).Node<ISize, ISize>(scaleAsyncPipeline);
    pendingCoTask.Start();
    scaleAsyncPipeline.divisorCoEvent.Send(2);
    const auto half = pendingCoTask.Result();
    assert(half.data.width == 400 && half.data.height == 200);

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

    RetryPipeline retryPipeline;
    auto coTask = pipeline::Node<void, void>(retryPipeline);
    coTask.Start();
    coTask.Result();
    assert(retryPipeline.attempts == 2 && retryPipeline.ratio == 1.5);

    for (auto mode : { Mode::Main, Mode::Mini, Mode::Both, Mode::Cancel }) {
        CheckSelection(mode);
    }
}