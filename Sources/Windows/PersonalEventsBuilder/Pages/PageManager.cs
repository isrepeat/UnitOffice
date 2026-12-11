using Windows.System;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Pages {
    internal sealed class PageManager {
        public bool CanGoBack => this.frame.CanGoBack;
        public WorkspacePage? CurrentWorkspace => this.frame.Content as WorkspacePage;

        private readonly Frame frame;

        public PageManager(Frame frame) {
            this.frame = frame;
        }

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
    }
}