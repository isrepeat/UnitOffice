namespace UDK.WinUI.Grid {
    internal interface INotifyGridRegionChanged {
        event System.EventHandler? RegionChanged;
    }

    internal interface IGridViewportContent {
        void ArrangeCells(GridArea visible, double width, double height);
    }

    internal interface IGridRegionOverlay {
        Microsoft.UI.Xaml.FrameworkElement? EndOverlay { get; }
    }
}