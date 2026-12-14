using System;
using System.IO;
using System.Security;
using Windows.System;
using Windows.Graphics;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Navigation;
using Microsoft.UI.Windowing;

namespace PersonalEventsBuilder {
    public sealed partial class MainWindow : Window, UDK.IDisposableBase {
        private static Pages.PageManager st_PageManager => States.AppData.st_AppSessionState.PageManager;

        private bool wasMaximized;
        private SizeInt32 restoredSize;
        private const string st_WindowWidthValue = "WindowWidth";
        private const string st_WindowHeightValue = "WindowHeight";
        private const string st_WindowMaximizedValue = "WindowMaximized";

        public MainWindow() {
            this.InitializeComponent();
            States.AppData.st_AppSessionState.InitializeNavigation(this.PageFrame);
            this.Title = Localization.UiStrings.st_Get("Tr_AppTitle");
            this.WindowTitleBar.CloseRequested += this.Close;
            this.WindowTitleBar.AttachTo(this);
            MainWindow.st_PageManager.NavigateTo<Pages.WorkspacePage>();
            this.RestoreWindowState();
            this.AppWindow.Changed += this.OnAppWindowChanged;
            this.Closed += this.OnClosed;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.Closed -= this.OnClosed;
            this.AppWindow.Changed -= this.OnAppWindowChanged;
            this.WindowTitleBar.CloseRequested -= this.Close;
            this.PageFrame.Navigated -= this.OnPageNavigated;
            ((UDK.IDisposableBase)States.AppData.st_AppSessionState).Dispose();
        }

        //
        // Internal
        //
        private void RestoreWindowState() {
            var appWindow = this.AppWindow;
            this.restoredSize = appWindow.Size;
            var width = Helpers.UserSettings.st_Read(st_WindowWidthValue, 0);
            var height = Helpers.UserSettings.st_Read(st_WindowHeightValue, 0);
            if (width > 0 && height > 0) {
                appWindow.Resize(new SizeInt32 { Width = width, Height = height });
                this.restoredSize = appWindow.Size;
            }

            if (Helpers.UserSettings.st_Read(st_WindowMaximizedValue, 0) == 1
                && appWindow.Presenter is OverlappedPresenter presenter) {
                this.wasMaximized = true;
                presenter.Maximize();
            }
        }

        private void OnAppWindowChanged(AppWindow sender, AppWindowChangedEventArgs args) {
            if ((!args.DidSizeChange && !args.DidPresenterChange) || sender.Presenter is not OverlappedPresenter presenter) {
                return;
            }

            switch (presenter.State) {
                case OverlappedPresenterState.Restored:
                    this.restoredSize = sender.Size;
                    this.wasMaximized = false;
                    break;
                case OverlappedPresenterState.Maximized:
                    this.wasMaximized = true;
                    break;
            }
        }

        private void OnClosed(object sender, WindowEventArgs args) {
            ((UDK.IDisposableBase)this).Dispose();
            try {
                Helpers.UserSettings.st_Write(st_WindowWidthValue, this.restoredSize.Width);
                Helpers.UserSettings.st_Write(st_WindowHeightValue, this.restoredSize.Height);
                Helpers.UserSettings.st_Write(st_WindowMaximizedValue, this.wasMaximized ? 1 : 0);
            } catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or SecurityException) {
                App.st_LogError(exception);
            }
        }

        private void OnRootPreviewKeyDown(object sender, KeyRoutedEventArgs args) {
            var keyboardShortcut = UDK.WinUI.Navigation.KeyboardShortcut.st_FromKey(args.Key);
            if (MainWindow.st_PageManager.TryExecuteAnchor(keyboardShortcut, args.KeyStatus.WasKeyDown)) {
                args.Handled = true;
                return;
            }
            if (args.Key == VirtualKey.Tab) {
                args.Handled = true;
                MainWindow.st_PageManager.DispatchKey(args.Key);
            }
        }

        private void OnPageNavigated(object sender, NavigationEventArgs args) {
            var pageManager = MainWindow.st_PageManager;
            this.WindowTitleBar.UpdateNavigationState(pageManager.CurrentWorkspace is not null, pageManager.CanGoBack);
        }
    }
}