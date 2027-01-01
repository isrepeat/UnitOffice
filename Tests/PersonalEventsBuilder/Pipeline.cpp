#include "UnitOffice/PersonalEventsBuilder.Core/Udk/Pipeline/Pipeline.h"

#include <cassert>

namespace pipeline = unitoffice::personaleventsbuilder::core::udk::pipeline;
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
            static constexpr auto calculateAspectRatio = [](const Size& size) {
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
            static constexpr auto scale = [](const Size& size) {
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

    template<class TValue>
    concept AcceptsRatio = requires(TValue value) {
        value.template Node<IAspectRatio, void>(camera.inAspectRatio);
    };

    template<class TValue>
    concept AcceptsOutputAsInput = requires(TValue value) {
        value.template Node<ISize, void>(window.outSize);
    };

    static_assert(!AcceptsRatio<SizeValue_t>);
    static_assert(!AcceptsOutputAsInput<SizeValue_t>);
    static_assert(AcceptsRatio<pipeline::Value<IAspectRatio>>);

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

    void CheckSelection(Mode mode) {
        Flow_t flow;
        Size size{ 800, 400 }, preview{}, scaled{}, mini{};
        Projection projection{};
        double ratio{};
        Mode selected{};
        flow.Bind(window.outSize, size);
        flow.Bind(viewport.inSize, projection);
        flow.Bind(camera.inAspectRatio, ratio);
        flow.Bind(minimap.inSize, scaled);
        flow.Bind(ui.inSize, mini);
        flow.Bind(selector.inSize, preview);
        flow.Bind(selector.outMode, selected);

        Selection selection;
        auto task = resize.Execute(flow, selection);
        task.Start();
        assert(!task.Done() && selection.pending && preview.width == 800);
        assert(ratio == 0 && mini.width == 0);
        size.width = 1600;
        selection.Select(mode);
        assert(task.Done());
        task.Result();
        assert(selected == mode);
        assert(ratio == (mode == Mode::Main || mode == Mode::Both ? 2.0 : 0.0));
        assert(mini.width == (mode == Mode::Mini || mode == Mode::Both ? 200 : 0));
    }
}

int main() {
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

    int attempts = 0;
    auto task = retry.Execute(flow, attempts);
    task.Start();
    task.Result();
    assert(attempts == 2 && ratio == 1.5);

    for (auto mode : { Mode::Main, Mode::Mini, Mode::Both, Mode::Cancel }) {
        CheckSelection(mode);
    }
}