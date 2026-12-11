using System;

using Microsoft.UI.Xaml;

namespace UDK.WinUI.Navigation {
    public interface IKeyboardNavigationArea {
        FrameworkElement? CurrentFocusElement { get; }
        event EventHandler? CurrentFocusElementChanged;

        bool FocusArea();
        bool Move(UDK.WinUI.Grid.Navigation.enums.NavigationDirection navigationDirection);
    }
}