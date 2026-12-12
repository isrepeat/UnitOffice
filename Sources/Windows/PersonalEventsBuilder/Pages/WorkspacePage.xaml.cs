using System.Collections.Generic;

using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage :
        Page,
        IPageKeyHandler,
        UDK.IDisposableBase {
        public UDK.WinUI.Grid.GridComposition EventGrids { get; }

        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        private readonly WorkspacePageParts.WorkspaceNavigation workspaceNavigation;

        public XamlUICommand OnApplyCandidateCommand { get; } = new XamlUICommand();

        public WorkspacePage() {
            this.InitializeComponent();
            this.OnApplyCandidateCommand.ExecuteRequested += this.OnApplyCandidate;
            this.EventGrids = new UDK.WinUI.Grid.GridComposition(
                columnAxis: new UDK.WinUI.Grid.SharedGridAxis { Step = 90 },
                rowAxis: new UDK.WinUI.Grid.SharedGridAxis()
            );
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.workspaceNavigation = new WorkspacePageParts.WorkspaceNavigation(this, this.EventGrids, this.Commands, this.NavigationFrame);
            this.Loaded += this.OnInitialLoad;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.Loaded -= this.OnInitialLoad;
            this.OnApplyCandidateCommand.ExecuteRequested -= this.OnApplyCandidate;
            ((UDK.IDisposableBase)this.workspaceNavigation).Dispose();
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
        // Commands
        //
        private void OnApplyCandidate(XamlUICommand sender, ExecuteRequestedEventArgs args) {
            if (args.Parameter is IReadOnlyDictionary<int, string> values) {
                this.EventForm.FillFromRow(values);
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