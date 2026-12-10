using System.Collections.Generic;

namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationSurface {
        IEnumerable<INavigationTarget> EnumerateNavigationTargets();
    }
}