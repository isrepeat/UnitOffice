using Microsoft.UI.Xaml;

namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationTarget {
        FrameworkElement FocusElement { get; }

        GridArea GetNavigationBounds();
        bool TryActivate();
        void Deactivate();
    }
}