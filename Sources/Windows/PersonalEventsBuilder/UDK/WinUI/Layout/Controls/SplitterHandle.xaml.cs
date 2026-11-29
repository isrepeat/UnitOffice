using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

namespace UDK.WinUI.Layout.Controls {
    public sealed partial class SplitterHandle : UserControl {
        private bool columns;
        internal event Action? ResizeStarted;
        internal event Action? ResetRequested;
        internal event Action<double>? ResizeDelta;
        private static readonly Microsoft.UI.Input.InputCursor st_rowCursor = LayoutCursors.Load(CursorName.Rows, Microsoft.UI.Input.InputSystemCursorShape.SizeNorthSouth);
        private static readonly Microsoft.UI.Input.InputCursor st_columnCursor = LayoutCursors.Load(CursorName.Columns, Microsoft.UI.Input.InputSystemCursorShape.SizeWestEast);

        public SplitterHandle() {
            this.InitializeComponent();
            this.Grip.AddHandler(UIElement.DoubleTappedEvent, new DoubleTappedEventHandler(this.OnDoubleTapped), true);
        }

        internal void SetDirection(bool columns) {
            this.columns = columns;
            this.ProtectedCursor = columns ? st_columnCursor : st_rowCursor;
        }

        internal void SetGripStyle(Style style) => this.Grip.Style = style;

        private void OnDragStarted(object sender, DragStartedEventArgs args) => this.ResizeStarted?.Invoke();

        private void OnDragDelta(object sender, DragDeltaEventArgs args) =>
            this.ResizeDelta?.Invoke(this.columns ? args.HorizontalChange : args.VerticalChange);

        private void OnDoubleTapped(object sender, DoubleTappedRoutedEventArgs args) {
            this.ResetRequested?.Invoke();
            args.Handled = true;
        }
    }
}