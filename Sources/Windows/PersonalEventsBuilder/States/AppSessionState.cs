using System;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.States {
    internal sealed class AppSessionState {
        internal Operations Operations { get; }

        private Pages.PageManager? pageManager;
        public Pages.PageManager PageManager => this.pageManager
            ?? throw new InvalidOperationException("Application navigation has not been initialized.");

        internal AppSessionState() {
            this.Operations = new Operations();
        }

        public void InitializeNavigation(Frame frame) {
            if (this.pageManager is not null) {
                throw new InvalidOperationException("Application navigation has already been initialized.");
            }

            this.pageManager = new Pages.PageManager(frame);
        }
    }
}