using System.ComponentModel;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace PersonalEventsBuilder.Controls {
    public sealed partial class OperationsIndicator : UserControl, UDK.IDisposableBase {
        private States.Operations Operations => States.AppData.st_AppSessionState.Operations;
        private States.OperationState GlobalOperationState => this.Operations.GlobalOperationState;

        public OperationsIndicator() {
            this.InitializeComponent();
            this.Loaded += (_, _) => {
                this.GlobalOperationState.PropertyChanged += this.OnGlobalOperationStateChanged;
            };
            this.Unloaded += (_, _) => {
                this.GlobalOperationState.PropertyChanged -= this.OnGlobalOperationStateChanged;
            };
        }

        private void OnGlobalOperationStateChanged(object? sender, PropertyChangedEventArgs args) {
            if (!this.GlobalOperationState.IsBusy) {
                this.OperationsFlyout.Hide();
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