using System;
using Windows.UI.Core;
using Windows.System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Input;

namespace UDK.WinUI.Navigation {
    internal sealed class KeyRepeatDispatcher {
        private VirtualKey repeatKey;
        private readonly TimeSpan repeatDelay;
        private readonly TimeSpan repeatInterval;
        private readonly DispatcherTimer repeatTimer = new();
        private Func<VirtualKey, bool>? dispatchKeyDown;
        private InputActivationListener? inputActivationListener;

        internal KeyRepeatDispatcher(FrameworkElement owner, TimeSpan repeatDelay, TimeSpan repeatInterval) {
            this.repeatDelay = repeatDelay;
            this.repeatInterval = repeatInterval;
            owner.PreviewKeyDown += (_, args) => {
                if (args.Key != this.repeatKey) {
                    this.Stop();
                }
            };
            owner.PreviewKeyUp += (_, args) => {
                if (args.Key == this.repeatKey) {
                    this.Stop();
                }
            };
            owner.Loaded += this.OnLoaded;
            owner.Unloaded += this.OnUnloaded;
            if (owner.IsLoaded) {
                this.AttachWindow(owner);
            }
            this.repeatTimer.Tick += this.OnRepeatTick;
        }

        internal void Start(KeyRoutedEventArgs args, Func<VirtualKey, bool> dispatchKeyDown) {
            args.Handled = true;
            if (args.KeyStatus.WasKeyDown) {
                return;
            }
            this.Stop();
            this.repeatKey = args.Key;
            this.dispatchKeyDown = dispatchKeyDown;
            this.repeatTimer.Interval = this.repeatDelay;
            this.repeatTimer.Start();
            if (!dispatchKeyDown(args.Key)) {
                this.Stop();
            }
        }

        internal void Stop() {
            this.repeatTimer.Stop();
            this.repeatKey = VirtualKey.None;
            this.dispatchKeyDown = null;
        }

        internal static bool IsDown(VirtualKey key) =>
            InputKeyboardSource.GetKeyStateForCurrentThread(key).HasFlag(CoreVirtualKeyStates.Down);

        private void OnRepeatTick(object? sender, object args) {
            if (this.dispatchKeyDown is not { } dispatch || !IsDown(this.repeatKey)) {
                this.Stop();
                return;
            }
            this.repeatTimer.Interval = this.repeatInterval;
            if (!dispatch(this.repeatKey)) {
                this.Stop();
            }
        }

        private void OnLoaded(object sender, RoutedEventArgs args) => this.AttachWindow((FrameworkElement)sender);

        private void AttachWindow(FrameworkElement owner) {
            if (this.inputActivationListener is null) {
                this.inputActivationListener = InputActivationListener.GetForWindowId(owner.XamlRoot.ContentIslandEnvironment.AppWindowId);
                this.inputActivationListener.InputActivationChanged += this.OnInputActivationChanged;
            }
        }

        private void OnUnloaded(object sender, RoutedEventArgs args) {
            this.Stop();
            if (this.inputActivationListener is not null) {
                this.inputActivationListener.InputActivationChanged -= this.OnInputActivationChanged;
                this.inputActivationListener = null;
            }
        }

        private void OnInputActivationChanged(InputActivationListener sender, InputActivationListenerActivationChangedEventArgs args) {
            if (sender.State == InputActivationState.Deactivated) {
                this.Stop();
            }
        }
    }
}