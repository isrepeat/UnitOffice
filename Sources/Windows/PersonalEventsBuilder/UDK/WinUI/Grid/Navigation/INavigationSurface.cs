using System.Collections.Generic;

namespace UDK.WinUI.Grid.Navigation {
    public interface INavigationSurface {
        IReadOnlyList<INavigationTarget> Targets { get; }
    }
}