namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationTarget {
        GridArea GetNavigationBounds();
        bool TryActivate();
        void Deactivate();
    }
}