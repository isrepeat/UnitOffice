using System;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.States {
    internal sealed class AppSessionState : UDK.IDisposableBase {
        internal Operations Operations { get; }

        private Pages.PageManager? pageManager;
        public Pages.PageManager PageManager => this.pageManager
            ?? throw new InvalidOperationException("Application navigation has not been initialized.");

        internal AppSessionState() {
            this.Operations = new Operations();
        }

        //
        // UDK.IDisposableBase
        //
        void UDK.IDisposableBase.DisposeCore() {
            try {
                ((UDK.IDisposableBase?)this.pageManager)?.Dispose();
            } finally {
                this.pageManager = null;
                ((UDK.IDisposableBase)this.Operations).Dispose();
            }
        }

        //
        // API
        //
        public void InitializeNavigation(Frame frame) {
            ObjectDisposedException.ThrowIf(((UDK.IDisposableBase)this).IsDisposed, this);
            if (this.pageManager is not null) {
                throw new InvalidOperationException("Application navigation has already been initialized.");
            }

            this.pageManager = new Pages.PageManager(frame);
        }
    }
}