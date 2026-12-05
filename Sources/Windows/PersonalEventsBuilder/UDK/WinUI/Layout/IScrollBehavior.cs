using System;

using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;

namespace UDK.WinUI.Layout {
    public interface IScrollBehavior {
        IDisposable Attach(ScrollViewer viewer);
    }

    public interface IHorizontalScrollConnection : IDisposable {
        ScrollBar HorizontalBar { get; }
    }
}