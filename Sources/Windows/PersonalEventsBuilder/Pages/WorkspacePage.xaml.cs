using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage :
        Page,
        IPageKeyHandler,
        UDK.IDisposableBase {
        public UDK.WinUI.Grid.GridComposition EventGrids { get; }

        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        private readonly WorkspacePageParts.WorkspaceNavigation workspaceNavigation;

        public WorkspacePage() {
            this.InitializeComponent();
            this.NavigationCacheMode = NavigationCacheMode.Required;
            this.EventGrids = new UDK.WinUI.Grid.GridComposition(
                columnAxis: new UDK.WinUI.Grid.SharedGridAxis { Step = 90 },
                rowAxis: new UDK.WinUI.Grid.SharedGridAxis()
            );
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.workspaceNavigation = new WorkspacePageParts.WorkspaceNavigation(this.Workspace, this.EventGrids, this.Commands, this.NavigationFrame);
            this.Loaded += this.OnInitialLoad;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.Loaded -= this.OnInitialLoad;
            ((UDK.IDisposableBase)this.WorkspacePageViewModel).Dispose();
            ((UDK.IDisposableBase)this.workspaceNavigation).Dispose();
            ((UDK.IDisposableBase)this.NavigationFrame).Dispose();
        }

        //
        // IPageKeyHandler
        //
        void IPageKeyHandler.OnPageKeyDown(VirtualKey key) {
            if (key == VirtualKey.Tab) {
                this.workspaceNavigation.SwitchArea();
            }
        }

        //
        // Internal
        //
        private void OnInitialLoad(object sender, RoutedEventArgs args) {
            this.Loaded -= this.OnInitialLoad;
            this.Commands.FocusMode(this.WorkspacePageViewModel.SelectedModeId);
        }
    }
}