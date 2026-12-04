using System;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages {
    public sealed partial class WorkspacePage : Page {
        public ViewModels.WorkspacePageViewModel WorkspacePageViewModel { get; }

        private readonly UDK.WinUI.Navigation.KeyRepeatDispatcher keyRepeatDispatcher;

        public WorkspacePage() {
            this.InitializeComponent();
            this.WorkspacePageViewModel = new ViewModels.WorkspacePageViewModel();
            this.DataContext = this.WorkspacePageViewModel;
            this.keyRepeatDispatcher = new UDK.WinUI.Navigation.KeyRepeatDispatcher(this, TimeSpan.FromMilliseconds(200), TimeSpan.FromMilliseconds(50));
            this.PreviewKeyDown += this.OnWorkspaceKeyDown;
            this.Loaded += this.OnInitialLoad;
        }

        private void OnInitialLoad(object sender, RoutedEventArgs args) {
            this.Loaded -= this.OnInitialLoad;
            this.Commands.FocusMode(this.WorkspacePageViewModel.SelectedModeId);
        }

        private static bool HasNavigationModifier() =>
            UDK.WinUI.Navigation.KeyRepeatDispatcher.IsDown(VirtualKey.Control) || UDK.WinUI.Navigation.KeyRepeatDispatcher.IsDown(VirtualKey.Menu);


        private void OnWorkspaceKeyDown(object sender, KeyRoutedEventArgs args) {
            if (this.PaletteDrawer.IsPaneOpen) {
                if (args.Key == VirtualKey.Escape) {
                    this.PaletteDrawer.IsPaneOpen = false;
                    args.Handled = true;
                }
                return;
            }
            if (args.Key is not (VirtualKey.Tab or VirtualKey.Left or VirtualKey.Right or VirtualKey.Up or VirtualKey.Down) || HasNavigationModifier()) {
                return;
            }
            var area = this.FocusedNavigationArea();
            if (args.Key == VirtualKey.Tab) {
                var grid = this.WorkspacePageViewModel.EventNavigation;
                UDK.WinUI.Navigation.IKeyboardNavigationArea destination = ReferenceEquals(area, grid) ? this.Commands : grid;
                args.Handled = true;
                destination.FocusArea();
            } else if (area is not null) {
                this.keyRepeatDispatcher.Start(args, key => {
                    if (this.PaletteDrawer.IsPaneOpen || HasNavigationModifier() || !ReferenceEquals(area, this.FocusedNavigationArea())) {
                        return false;
                    }
                    area.MoveFocus(key);
                    return true;
                });
            }
        }

        private UDK.WinUI.Navigation.IKeyboardNavigationArea? FocusedNavigationArea() {
            var element = FocusManager.GetFocusedElement(this.XamlRoot) as DependencyObject;
            while (element is not null && element != this) {
                if (element == this.Commands) {
                    return this.Commands;
                }
                if (element is Views.EventForm) {
                    return this.WorkspacePageViewModel.EventNavigation;
                }
                element = VisualTreeHelper.GetParent(element);
            }
            return null;
        }

        private void OnOpenPalette(object sender, RoutedEventArgs args) {
            this.keyRepeatDispatcher.Stop();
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