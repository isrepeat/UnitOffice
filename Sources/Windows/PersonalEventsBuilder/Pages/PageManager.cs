using Windows.System;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace PersonalEventsBuilder.Pages {
    internal sealed class PageManager : UDK.IDisposableBase {
        public bool CanGoBack => this.frame.CanGoBack;
        public WorkspacePage? CurrentWorkspace => this.frame.Content as WorkspacePage;
        internal UDK.WinUI.Navigation.NavigationAnchorManager NavigationAnchorManager { get; }

        private readonly Frame frame;
        private WorkspacePage? workspacePage;
        private UDK.IDisposableBase? transientPage;

        public PageManager(Frame frame) {
            this.NavigationAnchorManager = new UDK.WinUI.Navigation.NavigationAnchorManager();
            this.frame = frame;
            this.frame.Navigated += this.OnNavigated;
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            this.frame.Navigated -= this.OnNavigated;
            this.transientPage?.Dispose();
            this.transientPage = null;
            ((UDK.IDisposableBase?)this.workspacePage)?.Dispose();
            this.workspacePage = null;
        }

        //
        // API
        //
        public bool NavigateTo<TPage>() where TPage : Page {
            var pageType = typeof(TPage);
            return this.frame.CurrentSourcePageType != pageType && this.frame.Navigate(pageType);
        }

        public void GoBack() {
            if (this.CanGoBack) {
                this.frame.GoBack();
            }
        }

        public void DispatchKey(VirtualKey key) {
            if (this.frame.Content is IPageKeyHandler handler) {
                handler.OnPageKeyDown(key);
            }
        }

        //
        // Internal
        //
        internal bool TryExecuteAnchor(UDK.WinUI.Navigation.KeyboardShortcut keyboardShortcut, bool isRepeat) {
            if (this.frame.Content is IPageKeyHandler handler && handler.TryExecuteAnchor(keyboardShortcut, isRepeat)) {
                return true;
            }
            return this.NavigationAnchorManager.TryExecute(keyboardShortcut, isRepeat);
        }

        private void OnNavigated(object sender, NavigationEventArgs args) {
            // Освобождаем временную страницу только после успешного перехода.
            var previousPage = this.transientPage;
            if (args.Content is WorkspacePage workspacePage) {
                this.workspacePage = workspacePage;
                this.transientPage = null;
            } else {
                this.transientPage = args.Content as UDK.IDisposableBase;
            }
            if (!ReferenceEquals(previousPage, args.Content)) {
                previousPage?.Dispose();
            }
        }
    }
}