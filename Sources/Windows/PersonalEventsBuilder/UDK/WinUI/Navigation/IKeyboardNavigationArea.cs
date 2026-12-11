namespace UDK.WinUI.Navigation {
    public interface IKeyboardNavigationArea {
        bool FocusArea();
        bool Move(UDK.WinUI.Grid.Navigation.enums.NavigationDirection navigationDirection);
    }
}