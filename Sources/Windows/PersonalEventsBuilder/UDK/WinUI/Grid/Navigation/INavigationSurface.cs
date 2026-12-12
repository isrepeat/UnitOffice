using System.Collections.Generic;

using Windows.System;

namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationSurface {
        IEnumerable<INavigationTarget> EnumerateNavigationTargets();

        bool HandleKey(INavigationTarget target, VirtualKey key) => false;

        bool HandleCharacter(INavigationTarget target, char character) => false;

        bool AllowsMove(enums.NavigationDirection direction, long axisOffset) {
            return true;
        }
    }
}