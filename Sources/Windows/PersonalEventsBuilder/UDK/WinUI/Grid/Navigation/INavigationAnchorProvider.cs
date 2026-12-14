namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationAnchorProvider<TKey> {
        INavigationTarget? PrepareAnchor(TKey key);
    }
}