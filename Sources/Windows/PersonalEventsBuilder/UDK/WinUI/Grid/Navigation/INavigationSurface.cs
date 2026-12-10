using System.Collections.Generic;

namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationSurface {
        IEnumerable<INavigationTarget> EnumerateNavigationTargets();

        bool AllowsMove(enums.NavigationDirection direction, long axisOffset) {
            return true;
        }
    }
}