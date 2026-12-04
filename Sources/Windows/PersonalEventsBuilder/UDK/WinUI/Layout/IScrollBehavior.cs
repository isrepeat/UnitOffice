using System;

using Microsoft.UI.Xaml.Controls;

namespace UDK.WinUI.Layout {
    public interface IScrollBehavior {
        IDisposable Attach(ScrollViewer viewer);
    }
}