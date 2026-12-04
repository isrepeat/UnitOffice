using System;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage : Page {
        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        public WorkspacePage() {
            this.InitializeComponent();
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.PreviewKeyDown += this.OnWorkspaceKeyDown;
            this.Loaded += this.OnInitialLoad;
        }

        private void OnInitialLoad(object sender, RoutedEventArgs args) {
            this.Loaded -= this.OnInitialLoad;
            this.Commands.FocusMode(this.WorkspacePageViewModel.SelectedModeId);
        }

        private void OnWorkspaceKeyDown(object sender, KeyRoutedEventArgs args) {
            if (this.PaletteDrawer.IsPaneOpen && args.Key == VirtualKey.Escape) {
                this.PaletteDrawer.IsPaneOpen = false;
                args.Handled = true;
            }
        }

        private void OnOpenPalette(object sender, RoutedEventArgs args) {
            this.PaletteDrawer.OpenPaneLength = Math.Min(336, this.ActualWidth);
            this.PaletteDrawer.IsPaneOpen = true;
            this.Palette.FocusCloseButton();
        }

        private void OnClosePalette(object? sender, EventArgs args) => this.PaletteDrawer.IsPaneOpen = false;

        private void OnPaletteClosed(SplitView sender, object args) {
            this.PaletteButton.Focus(FocusState.Programmatic);
        }
    }
}