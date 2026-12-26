using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;


namespace PersonalEventsBuilder.Controls {
    public sealed partial class OperationsIndicator : UserControl, UDK.IDisposableBase {
        public UDK.WinUI.Operations.OperationRegistry Registry {
            get => (UDK.WinUI.Operations.OperationRegistry)this.GetValue(RegistryProperty);
            set => this.SetValue(RegistryProperty, value);
        }
        public static readonly DependencyProperty RegistryProperty = DependencyProperty.Register(
            nameof(Registry), typeof(UDK.WinUI.Operations.OperationRegistry), typeof(OperationsIndicator), new PropertyMetadata(null));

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
            foreach (var activeOperation in this.Registry.GlobalState.ActiveOperations) {
                activeOperation.UpdateElapsed();
            }
        }

        private void OnCancel(object sender, RoutedEventArgs args) {
            if (sender is Button { DataContext: UDK.WinUI.Operations.ActiveOperation { CanCancel: true } activeOperation }) {
                this.Registry.Cancel(activeOperation.Id);
            }
        }

        private void OnCancelAll(object sender, RoutedEventArgs args) {
            this.Registry.CancelAll();
        }
    }
}