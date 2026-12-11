using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

namespace UDK.WinUI.Layout.Controls {
    public sealed partial class SplitterHandle : UserControl, UDK.IDisposableBase {
        private bool columns;
        internal event Action? ResizeStarted;
        internal event Action? ResetRequested;
        internal event Action<double>? ResizeDelta;
        private static readonly Microsoft.UI.Input.InputCursor st_horizontalSplitterCursor = LayoutCursors.st_Load(CursorName.HorizontalSplitter, Microsoft.UI.Input.InputSystemCursorShape.SizeNorthSouth);
        private static readonly Microsoft.UI.Input.InputCursor st_verticalSplitterCursor = LayoutCursors.st_Load(CursorName.VerticalSplitter, Microsoft.UI.Input.InputSystemCursorShape.SizeWestEast);

        public SplitterHandle() {
            this.InitializeComponent();
            this.Grip.AddHandler(UIElement.DoubleTappedEvent, new DoubleTappedEventHandler(this.OnDoubleTapped), true);
        }

        internal void SetDirection(bool columns) {
            this.columns = columns;
            this.ProtectedCursor = columns ? st_verticalSplitterCursor : st_horizontalSplitterCursor;
        }

        internal void SetGripStyle(Style style) => this.Grip.Style = style;

        internal void ConfigureHitArea(Thumb visual, ControlTemplate template) {
            this.Grip.Template = template;
            bool pointerOver = false;
            this.Grip.PointerEntered += (_, _) => {
                pointerOver = true;
                VisualStateManager.GoToState(visual, "PointerOver", true);
            };
            this.Grip.PointerExited += (_, _) => {
                pointerOver = false;
                VisualStateManager.GoToState(visual, "Normal", true);
            };
            this.Grip.DragStarted += (_, _) => VisualStateManager.GoToState(visual, "Pressed", true);
            this.Grip.DragCompleted += (_, _) => VisualStateManager.GoToState(visual, pointerOver ? "PointerOver" : "Normal", true);
        }

        private void OnDragStarted(object sender, DragStartedEventArgs args) => this.ResizeStarted?.Invoke();

        private void OnDragDelta(object sender, DragDeltaEventArgs args) =>
            this.ResizeDelta?.Invoke(this.columns ? args.HorizontalChange : args.VerticalChange);

        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            this.ResetRequested?.Invoke();
            args.Handled = true;
        }
    }
}