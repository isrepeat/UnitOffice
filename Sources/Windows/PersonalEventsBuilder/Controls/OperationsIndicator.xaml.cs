using System;

using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Controls {
    public sealed partial class OperationsIndicator : UserControl, UDK.IDisposableBase {
        private States.Operations Operations => States.AppData.st_AppSessionState.Operations;
        private States.OperationState GlobalOperationState => this.Operations.GlobalOperationState;

        private readonly DispatcherTimer elapsedTimer;

        public OperationsIndicator() {
            this.InitializeComponent();
            this.elapsedTimer = new DispatcherTimer {
                Interval = TimeSpan.FromMilliseconds(100),
            };
            this.elapsedTimer.Tick += this.OnTick;
            this.OperationsFlyout.Opened += (_, _) => {
                this.elapsedTimer.Start();
            };
            this.OperationsFlyout.Closed += (_, _) => {
                this.elapsedTimer.Stop();
            };
            this.Unloaded += (_, _) => {
                this.elapsedTimer.Stop();
            };
        }

        private void OnTick(object? sender, object args) {
            foreach (var activeOperation in this.GlobalOperationState.ActiveOperations) {
                activeOperation.UpdateElapsed();
            }
        }

        private void OnCancel(object sender, RoutedEventArgs args) {
            if (sender is Button { DataContext: States.ActiveOperation { CanCancel: true } activeOperation }) {
                this.Operations.nt_OperationManager.CancelOperation(activeOperation.Id);
            }
        }

        private void OnCancelAll(object sender, RoutedEventArgs args) {
            this.Operations.CancelAll();
        }
    }
}